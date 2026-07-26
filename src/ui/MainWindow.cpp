#include "ui/MainWindow.h"
#include <QApplication>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QSettings>
#include <QAction>
#include <QStyle>
#include <QCloseEvent>
#include <QFile>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QSizePolicy>
#include <QVBoxLayout>
#include "ui_mainwindow.h"
#include "config/ConnectionProfileStore.h"
#include "ui/ConnectionEditDialog.h"
#include "services/MqttSessionAdapter.h"
#include "config/ConfigConstants.h"
#include "domain/MqttError.h"

namespace {
class ConnectionCard : public QFrame
{
public:
    ConnectionCard(const ConnectionProfile &profile, bool online, QWidget *parent = nullptr)
        : QFrame(parent)
    {
        setObjectName(QStringLiteral("connectionCard"));
        auto *layout = new QHBoxLayout(this);
        layout->setContentsMargins(8, 6, 9, 6);
        layout->setSpacing(8);
        m_status = new QLabel(QStringLiteral("●"), this);
        m_status->setObjectName(QStringLiteral("connectionStatusDot"));
        m_status->setFixedWidth(10);
        m_status->setAlignment(Qt::AlignVCenter | Qt::AlignHCenter);
        auto *textLayout = new QVBoxLayout;
        textLayout->setContentsMargins(0, 0, 0, 0);
        textLayout->setSpacing(1);
        auto *name = new QLabel(profile.m_name, this);
        name->setObjectName(QStringLiteral("connectionCardName"));
        name->setTextFormat(Qt::PlainText);
        auto *address = new QLabel(QStringLiteral("%1:%2").arg(profile.m_host).arg(profile.m_port), this);
        address->setObjectName(QStringLiteral("connectionCardAddress"));
        address->setTextFormat(Qt::PlainText);
        m_arrow = new QLabel(QStringLiteral("›"), this);
        m_arrow->setObjectName(QStringLiteral("connectionCardArrow"));
        m_arrow->setAlignment(Qt::AlignCenter);
        m_arrow->setFixedWidth(14);
        textLayout->addWidget(name);
        textLayout->addWidget(address);
        layout->addWidget(m_status);
        layout->addLayout(textLayout, 1);
        layout->addWidget(m_arrow);
        setOnline(online);
    }

    void setOnline(bool online) { setDynamicProperty("online", online); }
    void setSelected(bool selected) { setDynamicProperty("selected", selected); }

private:
    void setDynamicProperty(const char *name, bool value)
    {
        setProperty(name, value);
        style()->unpolish(this);
        style()->polish(this);
        if (m_status) { m_status->style()->unpolish(m_status); m_status->style()->polish(m_status); }
        if (m_arrow) { m_arrow->style()->unpolish(m_arrow); m_arrow->style()->polish(m_arrow); }
    }
    QLabel *m_status = nullptr;
    QLabel *m_arrow = nullptr;
};
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_profileStore(nullptr), m_activeSession(nullptr), m_ui(nullptr), m_statusLabel(nullptr)
{
    m_profileStore = new ConnectionProfileStore(this);
    m_ui = new Ui::MainWindow;
    m_ui->setupUi(this);
    m_ui->leftPanel->setMinimumWidth(240);
    m_ui->splitter->setSizes(QList<int>() << 250 << 850);
    m_ui->verticalLayout->setContentsMargins(0, 0, 0, 0);
    m_ui->verticalLayout->setSpacing(0);
    m_ui->leftPanelLayout->setContentsMargins(0, 0, 0, 0);
    m_ui->leftPanelLayout->setStretch(1, 1);
    m_ui->connectionGroupBox->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    m_ui->connectionListView->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    m_ui->connectionGroupLayout->setContentsMargins(14, 10, 14, 0);
    m_ui->connectionGroupLayout->setSpacing(10);
    m_ui->connectionButtonLayout->setVerticalSpacing(8);
    m_ui->connectionGroupLayout->setStretch(0, 1);
    m_ui->widget->hide();
    m_ui->btnLinkHide->show();
    m_ui->btnLinkShow->setText(QStringLiteral("›"));
    m_ui->btnLinkHide->setText(QStringLiteral("‹"));
    m_ui->btnLinkShow->setFixedSize(34, 34);
    m_ui->btnLinkHide->setFixedSize(34, 34);
    m_ui->widget->setFixedWidth(42);
    m_ui->leftPanelLayout->setStretch(0, 0);
    m_ui->leftPanelLayout->setStretch(1, 1);
    m_ui->connectionGroupBox->setTitle(QStringLiteral("连接配置"));
    m_ui->newConnectionButton->setText(QStringLiteral("+  新建连接"));
    m_ui->copyConnectionButton->setText(QStringLiteral("▣  复制当前连接"));
    m_ui->connectionButtonLayout->addWidget(m_ui->newConnectionButton, 0, 0, 1, 2);
    m_ui->connectionButtonLayout->addWidget(m_ui->copyConnectionButton, 1, 0, 1, 2);
    m_ui->connectionListView->setContextMenuPolicy(Qt::CustomContextMenu);
    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    m_connectionNameLabel = new QLabel(this);
    m_connectionNameLabel->setObjectName(QStringLiteral("currentConnectionLabel"));
    statusBar()->addPermanentWidget(m_connectionNameLabel);
    statusBar()->addPermanentWidget(m_statusLabel, 1);
    setupConnections();
    refreshConnectionList();
    restoreSettings();
    updateUIState();
}

MainWindow::~MainWindow()
{
    saveSettings();
    for (auto it = m_sessions.begin(); it != m_sessions.end(); ++it) delete it.value();
    m_sessions.clear();
    delete m_ui;
}

void MainWindow::bindSession(MqttSessionAdapter *session)
{
    if (m_activeSession == session) return;
    m_activeSession = session;
    if (!session) return;
    sltStateChanged(session->state());
}

void MainWindow::unbindSession()
{
    if (!m_activeSession) return;
    m_activeSession = nullptr;
}

MqttSessionAdapter *MainWindow::getOrCreateSession(const QString &name)
{
    auto it = m_sessions.find(name);
    if (it != m_sessions.end()) return it.value();
    MqttSessionAdapter *a = new MqttSessionAdapter(this);
    m_sessions.insert(name, a);
    QObject::connect(a, &IMqttSessionAdapter::sigMessageReceived,
                     this, &MainWindow::sltMessageReceived);
    QObject::connect(a, &IMqttSessionAdapter::sigStateChanged, this,
                     [this, a, name](IMqttSessionAdapter::State state)
    {
        if (state == IMqttSessionAdapter::State::Connected) synchronizeSession(a);
        updateConnectionCardState(name);
        updatePublishTargets();
        if (a == m_activeSession) sltStateChanged(state);
        else
        {
            updateUIState();
            updateStatusForSelectedConnection();
        }
    });
    QObject::connect(a, &IMqttSessionAdapter::sigErrorOccurred, this,
                     [this, a](MqttErrorCode code, const QString &description)
    {
        if (a == m_activeSession) sltError(code, description);
    });
    return a;
}

bool MainWindow::isCurrentConnectionSelected() const
{
    auto *item = m_ui->connectionListView->currentItem();
    if (!item || !m_activeSession) return false;
    return m_activeSession->state() == IMqttSessionAdapter::State::Connected
        && item->data(Qt::UserRole).toString() == m_currentProfile.m_name;
}

QString MainWindow::selectedConnectionName() const
{
    auto *item = m_ui->connectionListView->currentItem();
    return item ? item->data(Qt::UserRole).toString() : QString();
}

IMqttSessionAdapter::State MainWindow::sessionStateForConnection(const QString &connectionName) const
{
    auto it = m_sessions.find(connectionName);
    if (it == m_sessions.end())
    {
        return IMqttSessionAdapter::State::Disconnected;
    }

    return it.value()->state();
}

void MainWindow::sltNewConnection()
{
    ConnectionEditDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted)
    {
        ConnectionProfile profile = dialog.profile();
        if (profile.m_name.isEmpty()) { QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("连接名称不能为空")); return; }
        if (profile.m_host.isEmpty()) { QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("主机地址不能为空")); return; }
        m_profileStore->saveProfile(profile);
        refreshConnectionList();
    }
}

void MainWindow::sltEditConnection()
{
    auto *item = m_ui->connectionListView->currentItem();
    if (!item) return;
    QString name = selectedConnectionName();
    auto it = m_sessions.find(name);
    if (it != m_sessions.end() && it.value()->state() != IMqttSessionAdapter::State::Disconnected)
    { QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("当前正在连接该配置，不能修改。请先断开后再编辑。")); return; }
    ConnectionProfile profile = m_profileStore->findByName(name);
    if (!profile.isValid()) return;
    ConnectionEditDialog dialog(this);
    dialog.setProfile(profile);
    if (dialog.exec() == QDialog::Accepted)
    {
        ConnectionProfile np = dialog.profile();
        m_profileStore->saveProfile(np);
        synchronizeConnectedSessions();
        if (m_currentProfile.m_name == np.m_name) m_currentProfile = np;
        refreshConnectionList();
    }
}

void MainWindow::sltDeleteConnection()
{
    auto *item = m_ui->connectionListView->currentItem();
    if (!item) return;
    QString name = selectedConnectionName();
    auto it = m_sessions.find(name);
    if (it != m_sessions.end() && it.value()->state() != IMqttSessionAdapter::State::Disconnected)
    { QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("当前正在使用该连接，不能删除。请先断开后再删除。")); return; }
    if (QMessageBox::question(this, QStringLiteral("确认删除"), QStringLiteral("确定要删除连接 \"%1\" 吗？").arg(name), QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes)
    {
        if (it != m_sessions.end()) { delete it.value(); m_sessions.erase(it); }
        m_profileStore->deleteProfile(name);
        refreshConnectionList();
    }
}

void MainWindow::sltCopyConnection()
{
    auto *item = m_ui->connectionListView->currentItem();
    if (!item) return;
    ConnectionProfile profile = m_profileStore->findByName(selectedConnectionName());
    if (!profile.isValid()) return;

    const QString baseName = QStringLiteral("%1 副本").arg(profile.m_name);
    QString newName = baseName;
    int index = 2;
    while (m_profileStore->findByName(newName).isValid())
        newName = QStringLiteral("%1 %2").arg(baseName).arg(index++);

    profile.m_name = newName;

    ConnectionEditDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("复制连接配置"));
    dialog.setProfile(profile);
    if (dialog.exec() != QDialog::Accepted)
    {
        return;
    }

    ConnectionProfile copiedProfile = dialog.profile();
    if (copiedProfile.m_name.isEmpty()) { QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("连接名称不能为空")); return; }
    if (copiedProfile.m_host.isEmpty()) { QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("主机地址不能为空")); return; }
    if (m_profileStore->findByName(copiedProfile.m_name).isValid())
    {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("连接名称 \"%1\" 已存在").arg(copiedProfile.m_name));
        return;
    }

    m_profileStore->saveProfile(copiedProfile);
    refreshConnectionList();
    for (int i = 0; i < m_ui->connectionListView->count(); ++i)
    {
        auto *copied = m_ui->connectionListView->item(i);
        if (copied && copied->data(Qt::UserRole).toString() == copiedProfile.m_name)
        {
            m_ui->connectionListView->setCurrentItem(copied);
            break;
        }
    }
}

void MainWindow::sltConnect()
{
    auto *item = m_ui->connectionListView->currentItem();
    if (!item) return;
    QString name = selectedConnectionName();
    ConnectionProfile profile = m_profileStore->findByName(name);
    if (!profile.isValid()) { QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("连接配置 \"%1\" 不存在").arg(name)); return; }
    m_currentProfile = profile;
    m_profileStore->addRecentConnection(name);
    MqttSessionAdapter *adapter = getOrCreateSession(name);
    bindSession(adapter);
    if (adapter->state() != IMqttSessionAdapter::State::Disconnected)
    {
        sltStateChanged(adapter->state());
        return;
    }

    m_ui->subscribeWidget->setConnectionName(name);
    m_ui->subscribeWidget->mergeDefaultSubscriptions(profile.m_defaultSubscriptions,
                                                     profile.m_defaultQoS);
    adapter->sltConnect(profile);
    synchronizeSession(adapter);
}

void MainWindow::sltDisconnect()
{
    if (m_activeSession) m_activeSession->sltDisconnect();
}

void MainWindow::sltPublish(const QStringList &targets, const QString &topic,
                           const QByteArray &payload, int qos, bool retain)
{
    for (const QString &name : targets)
    {
        auto it = m_sessions.find(name);
        if (it != m_sessions.end() && it.value()->state() == IMqttSessionAdapter::State::Connected)
            it.value()->sltPublish(topic, payload, qos, retain);
    }
}

void MainWindow::sltSubscribe(const QString &topic, int qos)
{
    if (m_activeSession && m_activeSession->state() == IMqttSessionAdapter::State::Connected)
        m_activeSession->sltSubscribe(topic, qos);
}

void MainWindow::sltUnsubscribe(const QString &topic)
{
    if (m_activeSession && m_activeSession->state() == IMqttSessionAdapter::State::Connected)
        m_activeSession->sltUnsubscribe(topic);
}

void MainWindow::sltSubscriptionPaused(const QString &topic, bool paused, int qos)
{
    if (!m_activeSession || m_activeSession->state() != IMqttSessionAdapter::State::Connected) return;
    if (paused) m_activeSession->sltUnsubscribe(topic); else m_activeSession->sltSubscribe(topic, qos);
}

void MainWindow::synchronizeSession(MqttSessionAdapter *session)
{
    if (!session || session->state() == IMqttSessionAdapter::State::Disconnected) return;
    const auto plans = m_ui->subscribeWidget->subscriptionPlans();
    for (const auto &plan : plans)
    {
        if (!plan.paused)
        {
            session->sltSubscribe(plan.topic, plan.qos);
        }
    }
}

void MainWindow::synchronizeConnectedSessions()
{
    for (auto *session : m_sessions) synchronizeSession(session);
}

void MainWindow::updatePublishTargets()
{
    QStringList online;
    for (auto it = m_sessions.cbegin(); it != m_sessions.cend(); ++it)
        if (it.value()->state() == IMqttSessionAdapter::State::Connected) online.append(it.key());
    m_ui->publishWidget->sltUpdateConnectionTargets(online, selectedConnectionName());
}

void MainWindow::sltMessageReceived(const MessageRecord &record)
{
    m_ui->subscribeWidget->sltAddMessage(record);
}

void MainWindow::sltStateChanged(IMqttSessionAdapter::State state)
{
    updateUIState();
    updatePublishTargets();
    switch (state)
    {
        case IMqttSessionAdapter::State::Connected:
            m_statusLabel->setText(QStringLiteral("已连接到 %1").arg(m_currentProfile.m_name));
            m_statusLabel->setProperty("state", QStringLiteral("connected"));
            break;
        case IMqttSessionAdapter::State::Disconnected:
            m_statusLabel->setText(QStringLiteral("未连接"));
            m_statusLabel->setProperty("state", QStringLiteral("disconnected"));
            break;
        case IMqttSessionAdapter::State::Connecting:
            m_statusLabel->setText(QStringLiteral("正在连接..."));
            m_statusLabel->setProperty("state", QStringLiteral("connecting"));
            break;
        case IMqttSessionAdapter::State::Disconnecting:
            m_statusLabel->setText(QStringLiteral("正在断开..."));
            m_statusLabel->setProperty("state", QStringLiteral("disconnecting"));
            break;
    }
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
    updateStatusForSelectedConnection();
    updateConnectionCardState(m_currentProfile.m_name);
}

void MainWindow::sltError(MqttErrorCode code, const QString &description)
{
    QString errorText = mqttErrorToString(code);
    m_statusLabel->setText(QStringLiteral("错误: %1 - %2").arg(errorText, description));
    m_statusLabel->setProperty("state", QStringLiteral("error"));
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
    QMessageBox::warning(this, QStringLiteral("MQTT 错误"), QStringLiteral("[%1] %2").arg(errorText, description));
}

void MainWindow::sltConnectionSelected()
{
    QString name = selectedConnectionName();
    if (name.isEmpty()) return;
    auto it = m_sessions.find(name);
    if (it != m_sessions.end()) bindSession(it.value()); else unbindSession();
    ConnectionProfile profile = m_profileStore->findByName(name);
    m_ui->subscribeWidget->setConnectionName(name);
    if (profile.isValid())
    {
        m_currentProfile = profile;
    }
    updatePublishTargets();
    updateUIState();
    updateStatusForSelectedConnection();
}

void MainWindow::sltConnectionContextMenu(const QPoint &position)
{
    QListWidgetItem *item = m_ui->connectionListView->itemAt(position);
    if (!item) return;
    m_ui->connectionListView->setCurrentItem(item);
    const QString name = item->data(Qt::UserRole).toString();
    auto it = m_sessions.find(name);
    const bool connected = it != m_sessions.end()
                        && it.value()->state() == IMqttSessionAdapter::State::Connected;
    const bool busy = it != m_sessions.end()
                   && (it.value()->state() == IMqttSessionAdapter::State::Connecting
                    || it.value()->state() == IMqttSessionAdapter::State::Disconnecting);

    QMenu menu(this);
    QAction *connectAction = menu.addAction(connected ? QStringLiteral("断开连接")
                                                      : QStringLiteral("连接"));
    connectAction->setEnabled(!busy);
    QAction *editAction = menu.addAction(QStringLiteral("编辑连接设置"));
    editAction->setEnabled(!connected && !busy);
    QAction *deleteAction = menu.addAction(QStringLiteral("删除连接"));
    deleteAction->setEnabled(!connected && !busy);

    QAction *chosen = menu.exec(m_ui->connectionListView->viewport()->mapToGlobal(position));
    if (chosen == connectAction)
    {
        if (connected) sltDisconnect(); else sltConnect();
    }
    else if (chosen == editAction)
    {
        sltEditConnection();
    }
    else if (chosen == deleteAction)
    {
        sltDeleteConnection();
    }
}

void MainWindow::refreshConnectionList()
{
    m_ui->connectionListView->clear();
    QList<ConnectionProfile> profiles = m_profileStore->allProfiles();
    for (const auto &p : profiles)
    {
        auto *item = new QListWidgetItem(m_ui->connectionListView);
        item->setData(Qt::UserRole, p.m_name);
        auto it = m_sessions.find(p.m_name);
        const bool online = it != m_sessions.end()
                         && it.value()->state() == IMqttSessionAdapter::State::Connected;
        item->setSizeHint(QSize(190, 56));
        item->setToolTip(QStringLiteral("%1:%2").arg(p.m_host).arg(p.m_port));
        m_ui->connectionListView->setItemWidget(item,
                                                new ConnectionCard(p, online, m_ui->connectionListView));
    }
    updateUIState();
}

void MainWindow::updateStatusForSelectedConnection()
{
    const QString name = selectedConnectionName();
    const IMqttSessionAdapter::State state = sessionStateForConnection(name);

    switch (state)
    {
        case IMqttSessionAdapter::State::Connected:
            m_statusLabel->setText(QStringLiteral("已连接到 %1").arg(name));
            m_statusLabel->setProperty("state", QStringLiteral("connected"));
            break;
        case IMqttSessionAdapter::State::Connecting:
            m_statusLabel->setText(QStringLiteral("正在连接 %1...").arg(name));
            m_statusLabel->setProperty("state", QStringLiteral("connecting"));
            break;
        case IMqttSessionAdapter::State::Disconnecting:
            m_statusLabel->setText(QStringLiteral("正在断开 %1...").arg(name));
            m_statusLabel->setProperty("state", QStringLiteral("disconnecting"));
            break;
        case IMqttSessionAdapter::State::Disconnected:
            m_statusLabel->setText(name.isEmpty() ? QStringLiteral("未选择连接")
                                                   : QStringLiteral("%1 未连接").arg(name));
            m_statusLabel->setProperty("state", QStringLiteral("disconnected"));
            break;
    }

    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
}

void MainWindow::updateConnectionCardState(const QString &connectionName)
{
    if (connectionName.isEmpty())
    {
        return;
    }

    const bool online = sessionStateForConnection(connectionName) == IMqttSessionAdapter::State::Connected;
    for (int i = 0; i < m_ui->connectionListView->count(); ++i)
    {
        auto *item = m_ui->connectionListView->item(i);
        if (!item || item->data(Qt::UserRole).toString() != connectionName)
        {
            continue;
        }

        auto *card = dynamic_cast<ConnectionCard *>(m_ui->connectionListView->itemWidget(item));
        if (card)
        {
            card->setOnline(online);
        }
        break;
    }
}

void MainWindow::updateCurrentConnectionDisplay()
{
    const QString selectedName = selectedConnectionName();
    QString cn = selectedName.isEmpty() ? QStringLiteral("无") : selectedName;
    m_connectionNameLabel->setText(QStringLiteral("当前连接：%1").arg(cn));
}

void MainWindow::updateUIState()
{
    bool has = m_ui->connectionListView->currentItem() != nullptr;
    m_ui->newConnectionButton->setEnabled(true);
    m_ui->copyConnectionButton->setEnabled(has);
    m_ui->publishWidget->setEnabled(true);
    m_ui->subscribeWidget->setEnabled(true);
    updatePublishTargets();
    updateCurrentConnectionDisplay();
}

void MainWindow::sltBtnLinkHide()
{
    const QList<int> sizes = m_ui->splitter->sizes();
    if (!sizes.isEmpty() && sizes.first() > 0)
    {
        m_leftPanelLastWidth = sizes.first();
    }

    m_ui->leftPanel->hide();
    m_ui->btnLinkHide->hide();
    m_ui->widget->show();
}

void MainWindow::sltBtnLinkShow()
{
    m_ui->leftPanel->show();
    m_ui->widget->hide();
    m_ui->btnLinkHide->show();

    const int totalWidth = qMax(m_ui->splitter->width(), m_leftPanelLastWidth + 400);
    const int leftWidth = qBound(m_ui->leftPanel->minimumWidth(),
                                 m_leftPanelLastWidth,
                                 qMax(m_ui->leftPanel->minimumWidth(), totalWidth - 200));
    m_ui->splitter->setSizes(QList<int>() << leftWidth << qMax(200, totalWidth - leftWidth));
}

void MainWindow::setupConnections()
{
    connect(m_ui->btnLinkHide, &QPushButton::clicked, this, &MainWindow::sltBtnLinkHide);
    connect(m_ui->btnLinkShow, &QPushButton::clicked, this, &MainWindow::sltBtnLinkShow);

    connect(m_ui->newConnectionButton, &QPushButton::clicked, this, &MainWindow::sltNewConnection);
    connect(m_ui->copyConnectionButton, &QPushButton::clicked, this, &MainWindow::sltCopyConnection);
    connect(m_ui->connectionListView, &QListWidget::itemSelectionChanged, this, &MainWindow::sltConnectionSelected);
    connect(m_ui->connectionListView, &QListWidget::customContextMenuRequested,
            this, &MainWindow::sltConnectionContextMenu);
    connect(m_ui->connectionListView, &QListWidget::currentItemChanged, this,
            [this](QListWidgetItem *current)
    {
        for (int i = 0; i < m_ui->connectionListView->count(); ++i)
        {
            auto *item = m_ui->connectionListView->item(i);
            auto *card = dynamic_cast<ConnectionCard *>(m_ui->connectionListView->itemWidget(item));
            if (card) card->setSelected(item == current);
        }
    });
    connect(m_ui->connectionListView, &QListWidget::itemDoubleClicked, this, &MainWindow::sltConnect);
    connect(m_ui->publishWidget, &PublishWidget::sigPublishRequested, this, &MainWindow::sltPublish);
    connect(m_ui->subscribeWidget, &SubscribeWidget::sigSubscribeRequested, this, &MainWindow::sltSubscribe);
    connect(m_ui->subscribeWidget, &SubscribeWidget::sigUnsubscribeRequested, this, &MainWindow::sltUnsubscribe);
    connect(m_ui->subscribeWidget, &SubscribeWidget::sigSubscriptionPaused, this, &MainWindow::sltSubscriptionPaused);
    connect(m_ui->actionExit, &QAction::triggered, this, &QWidget::close);
    connect(m_ui->actionAbout, &QAction::triggered, this, [this]()
    { QMessageBox::about(this, QStringLiteral("关于 AjMqtt"), QStringLiteral("AjMqtt v3.2\n\n基于 Qt MQTT 的 MQTT 桌面工具\n(By Haoj)")); });

    auto makeTA = [this](QAction *a, const QString &p)
    { connect(a, &QAction::triggered, this, [this,a,p]()
      { if (!a->isChecked()) a->setChecked(true);
        if (a!=m_ui->actionThemeNormal) m_ui->actionThemeNormal->setChecked(false);
        if (a!=m_ui->actionThemeDay) m_ui->actionThemeDay->setChecked(false);
        if (a!=m_ui->actionThemeNight) m_ui->actionThemeNight->setChecked(false);
        applyStyleSheet(p);
        QSettings(ConfigConstants::kOrgName, ConfigConstants::kAppName).setValue(ConfigConstants::kThemeKey, a->objectName()); }); };
    makeTA(m_ui->actionThemeNormal, QStringLiteral(":/styles/src/ui/AjMqtt.qss"));
    makeTA(m_ui->actionThemeDay, QStringLiteral(":/styles/src/ui/AjMqtt-Day.qss"));
    makeTA(m_ui->actionThemeNight, QStringLiteral(":/styles/src/ui/AjMqtt-Night.qss"));

    QSettings s(ConfigConstants::kOrgName, ConfigConstants::kAppName);
    QString tn = s.value(ConfigConstants::kThemeKey, QStringLiteral("actionThemeNormal")).toString();
    if (tn == QStringLiteral("actionThemeDay"))
    { m_ui->actionThemeDay->setChecked(true); m_ui->actionThemeNormal->setChecked(false); applyStyleSheet(QStringLiteral(":/styles/src/ui/AjMqtt-Day.qss")); }
    else if (tn == QStringLiteral("actionThemeNight"))
    { m_ui->actionThemeNight->setChecked(true); m_ui->actionThemeNormal->setChecked(false); applyStyleSheet(QStringLiteral(":/styles/src/ui/AjMqtt-Night.qss")); }
}

void MainWindow::saveSettings()
{
    QSettings(ConfigConstants::kOrgName, ConfigConstants::kAppName).setValue(ConfigConstants::kWindowGeometry, saveGeometry());
    QSettings(ConfigConstants::kOrgName, ConfigConstants::kAppName).setValue(ConfigConstants::kWindowState, saveState());
}

void MainWindow::restoreSettings()
{
    QSettings s(ConfigConstants::kOrgName, ConfigConstants::kAppName);
    QByteArray g = s.value(ConfigConstants::kWindowGeometry).toByteArray();
    QByteArray st = s.value(ConfigConstants::kWindowState).toByteArray();
    if (!g.isEmpty()) restoreGeometry(g);
    if (!st.isEmpty()) restoreState(st);
}

void MainWindow::applyStyleSheet(const QString &p)
{
    QFile f(p);
    if (f.open(QIODevice::ReadOnly|QIODevice::Text))
        qApp->setStyleSheet(QString::fromUtf8(f.readAll()));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    bool has = false;
    for (auto it = m_sessions.begin(); it != m_sessions.end(); ++it)
        if (it.value()->state() != IMqttSessionAdapter::State::Disconnected) { has = true; break; }
    if (has && QMessageBox::question(this, QStringLiteral("确认退出"), QStringLiteral("当前有连接正在运行，确定要退出吗？"), QMessageBox::Yes|QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
    { event->ignore(); return; }
    saveSettings();
    event->accept();
}
