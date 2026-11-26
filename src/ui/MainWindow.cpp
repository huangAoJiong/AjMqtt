#include "ui/MainWindow.h"
#include <QApplication>
#include <QActionGroup>
#include <QDir>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QSettings>
#include <QAction>
#include <QStyle>
#include <QCloseEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QWidgetAction>
#include "LaThemeManager.h"
#include "ui_MainWindow.h"
#include "config/ConnectionProfileStore.h"
#include "ui/ConnectionEditDialog.h"
#include "services/MqttSessionAdapter.h"
#include "config/ConfigConstants.h"
#include "domain/MqttError.h"
#include "logging/BackgroundLogWriter.h"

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

    void setOnline(bool online)
    {
        m_status->setText(online ? QStringLiteral("●") : QString());
        setDynamicProperty("online", online);
    }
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

QString logPayloadText(const QByteArray &payload)
{
    QString text = QString::fromUtf8(payload);
    if (text.isEmpty() && !payload.isEmpty())
    {
        text = QStringLiteral("0x") + QString::fromLatin1(payload.toHex(' '));
    }
    text.replace(QLatin1Char('\r'), QStringLiteral("\\r"));
    text.replace(QLatin1Char('\n'), QStringLiteral("\\n"));
    return text;
}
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
        if (!m_profileStore->updateProfile(name, np))
        {
            QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("连接配置无法更新，名称可能已被占用。"));
            return;
        }
        synchronizeConnectedSessions();
        if (m_currentProfile.m_name == name) m_currentProfile = np;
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

void MainWindow::sltPublishLogRequested(const QStringList &targets, const QString &topic,
                                        const QByteArray &payload, int qos, bool retain,
                                        int count, int intervalMs, bool timed)
{
    if (!saveLogEnabled())
    {
        return;
    }

    const QString targetText = targets.join(QStringLiteral(","));
    if (timed)
    {
        const QString countText = count > 0
            ? QString::number(count)
            : QStringLiteral("不限");
        logTextIfEnabled(QStringLiteral("发布-定时启动 | 连接=%1 | 次数=%2 | 间隔=%3ms | QoS=%4 | Retain=%5 | topic=%6 | payload=%7")
            .arg(targetText,
                 countText,
                 QString::number(intervalMs),
                 QString::number(qos),
                 retain ? QStringLiteral("true") : QStringLiteral("false"),
                 topic,
                 logPayloadText(payload)));
        return;
    }

    logTextIfEnabled(QStringLiteral("发布 | 连接=%1 | QoS=%2 | Retain=%3 | topic=%4 | payload=%5")
        .arg(targetText,
             QString::number(qos),
             retain ? QStringLiteral("true") : QStringLiteral("false"),
             topic,
             logPayloadText(payload)));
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
    logTextIfEnabled(QStringLiteral("%1 | 消息时间=%2 | 连接=%3 | QoS=%4 | Retain=%5 | topic=%6 | payload=%7")
        .arg(MessageRecord::directionToString(record.m_direction),
             record.m_timestamp.toString(Qt::ISODateWithMs),
             record.m_connectionName,
             QString::number(record.m_qos),
             record.m_retain ? QStringLiteral("true") : QStringLiteral("false"),
             record.m_topic,
             logPayloadText(record.m_payload)));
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

void MainWindow::sltSaveLogToggled(bool checked)
{
    m_saveLogEnabled = checked;
    QSettings(ConfigConstants::kOrgName, ConfigConstants::kAppName)
        .setValue(ConfigConstants::kSaveLogEnabled, checked);
    if (checked)
    {
        BackgroundLogWriter::instance()->logText(QStringLiteral("保存日志已开启"));
    }
}

void MainWindow::sltLogMaxSizeChanged(int valueMb)
{
    QSettings(ConfigConstants::kOrgName, ConfigConstants::kAppName)
        .setValue(ConfigConstants::kLogFileMaxSizeMb, valueMb);
    applyLogSettings();
}

void MainWindow::sltLogBackupCountChanged(int count)
{
    QSettings(ConfigConstants::kOrgName, ConfigConstants::kAppName)
        .setValue(ConfigConstants::kLogFileBackupCount, count);
    applyLogSettings();
}

void MainWindow::setupConnections()
{
    setupLogToolControls();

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
    connect(m_ui->publishWidget, &PublishWidget::sigPublishLogRequested,
            this, &MainWindow::sltPublishLogRequested);
    connect(m_ui->subscribeWidget, &SubscribeWidget::sigSubscribeRequested, this, &MainWindow::sltSubscribe);
    connect(m_ui->subscribeWidget, &SubscribeWidget::sigUnsubscribeRequested, this, &MainWindow::sltUnsubscribe);
    connect(m_ui->subscribeWidget, &SubscribeWidget::sigSubscriptionPaused, this, &MainWindow::sltSubscriptionPaused);
    connect(m_ui->actionExit, &QAction::triggered, this, &QWidget::close);
    connect(m_ui->actionSaveLog, &QAction::toggled, this, &MainWindow::sltSaveLogToggled);
    connect(m_ui->actionAbout, &QAction::triggered, this, [this]()
    { QMessageBox::about(this, QStringLiteral("关于 AjMqtt"), QStringLiteral("AjMqtt v4.1\n\n基于 Qt MQTT 的 MQTT 桌面工具\n(By Haoj)")); });

    setupThemeMenu();
}

void MainWindow::setupLogToolControls()
{
    auto *container = new QWidget(m_ui->menu);
    auto *layout = new QHBoxLayout(container);
    layout->setContentsMargins(12, 6, 12, 6);
    layout->setSpacing(6);

    auto *sizeLabel = new QLabel(QStringLiteral("单文件(MB)"), container);
    m_logMaxSizeSpinBox = new QSpinBox(container);
    m_logMaxSizeSpinBox->setRange(1, 4096);
    m_logMaxSizeSpinBox->setValue(10);
    m_logMaxSizeSpinBox->setFixedWidth(82);

    auto *countLabel = new QLabel(QStringLiteral("保留文件"), container);
    m_logBackupCountSpinBox = new QSpinBox(container);
    m_logBackupCountSpinBox->setRange(0, 100);
    m_logBackupCountSpinBox->setValue(5);
    m_logBackupCountSpinBox->setFixedWidth(70);

    layout->addWidget(sizeLabel);
    layout->addWidget(m_logMaxSizeSpinBox);
    layout->addWidget(countLabel);
    layout->addWidget(m_logBackupCountSpinBox);

    auto *action = new QWidgetAction(m_ui->menu);
    action->setDefaultWidget(container);
    m_ui->menu->addAction(action);

    connect(m_logMaxSizeSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::sltLogMaxSizeChanged);
    connect(m_logBackupCountSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::sltLogBackupCountChanged);
}

void MainWindow::saveSettings()
{
    QSettings(ConfigConstants::kOrgName, ConfigConstants::kAppName).setValue(ConfigConstants::kWindowGeometry, saveGeometry());
    QSettings(ConfigConstants::kOrgName, ConfigConstants::kAppName).setValue(ConfigConstants::kWindowState, saveState());
    QSettings(ConfigConstants::kOrgName, ConfigConstants::kAppName).setValue(ConfigConstants::kSaveLogEnabled, m_saveLogEnabled);
    if (m_logMaxSizeSpinBox)
    {
        QSettings(ConfigConstants::kOrgName, ConfigConstants::kAppName)
            .setValue(ConfigConstants::kLogFileMaxSizeMb, m_logMaxSizeSpinBox->value());
    }
    if (m_logBackupCountSpinBox)
    {
        QSettings(ConfigConstants::kOrgName, ConfigConstants::kAppName)
            .setValue(ConfigConstants::kLogFileBackupCount, m_logBackupCountSpinBox->value());
    }
}

void MainWindow::restoreSettings()
{
    QSettings s(ConfigConstants::kOrgName, ConfigConstants::kAppName);
    QByteArray g = s.value(ConfigConstants::kWindowGeometry).toByteArray();
    QByteArray st = s.value(ConfigConstants::kWindowState).toByteArray();
    m_saveLogEnabled = s.value(ConfigConstants::kSaveLogEnabled, false).toBool();
    {
        QSignalBlocker blocker(m_ui->actionSaveLog);
        m_ui->actionSaveLog->setChecked(m_saveLogEnabled);
    }
    if (m_logMaxSizeSpinBox)
    {
        QSignalBlocker blocker(m_logMaxSizeSpinBox);
        m_logMaxSizeSpinBox->setValue(qBound(1, s.value(ConfigConstants::kLogFileMaxSizeMb, 10).toInt(), 4096));
    }
    if (m_logBackupCountSpinBox)
    {
        QSignalBlocker blocker(m_logBackupCountSpinBox);
        m_logBackupCountSpinBox->setValue(qBound(0, s.value(ConfigConstants::kLogFileBackupCount, 5).toInt(), 100));
    }
    applyLogSettings();
    if (!g.isEmpty()) restoreGeometry(g);
    if (!st.isEmpty()) restoreState(st);
}

bool MainWindow::saveLogEnabled() const
{
    return m_saveLogEnabled;
}

void MainWindow::logTextIfEnabled(const QString &message) const
{
    if (!m_saveLogEnabled)
    {
        return;
    }

    BackgroundLogWriter::instance()->logText(message);
}

void MainWindow::applyLogSettings()
{
    const int maxSizeMb = m_logMaxSizeSpinBox ? m_logMaxSizeSpinBox->value() : 10;
    const int backupCount = m_logBackupCountSpinBox ? m_logBackupCountSpinBox->value() : 5;
    BackgroundLogWriter::instance()->setMaxFileSize(static_cast<qint64>(maxSizeMb) * 1024 * 1024);
    BackgroundLogWriter::instance()->setMaxBackupFiles(backupCount);
}

void MainWindow::setupThemeMenu()
{
    m_ui->menuTheme->clear();

    QActionGroup *themeActionGroup = new QActionGroup(m_ui->menuTheme);
    themeActionGroup->setExclusive(true);

    QAction *defaultAction = m_ui->menuTheme->addAction(QStringLiteral("默认"));
    defaultAction->setCheckable(true);
    themeActionGroup->addAction(defaultAction);

    const QStringList themeNames = LA_THEME_NAMES();
    for (const QString &theme : themeNames)
    {
        QAction *themeAction = m_ui->menuTheme->addAction(theme);
        themeAction->setCheckable(true);
        themeAction->setData(theme);
        themeActionGroup->addAction(themeAction);
    }

    updateThemeMenuSelection();

    connect(m_ui->menuTheme, &QMenu::triggered, this, &MainWindow::sltThemeAction, Qt::UniqueConnection);
    connect(LA_THEME_MANAGER(), &LaThemeManager::sigThemeApplied,
            this, &MainWindow::updateThemeMenuSelection, Qt::UniqueConnection);
    connect(LA_THEME_MANAGER(), &LaThemeManager::sigThemeCleared,
            this, &MainWindow::updateThemeMenuSelection, Qt::UniqueConnection);
    connect(LA_THEME_MANAGER(), &LaThemeManager::sigThemesChanged,
            this, &MainWindow::setupThemeMenu, Qt::UniqueConnection);
}

void MainWindow::updateThemeMenuSelection()
{
    if (!m_ui || !m_ui->menuTheme)
    {
        return;
    }

    const QSignalBlocker blocker(m_ui->menuTheme);
    const QString currentThemeName = LA_THEME_MANAGER()->currentThemeName();

    for (QAction *action : m_ui->menuTheme->actions())
    {
        if (!action->isCheckable())
        {
            continue;
        }

        const bool isDefaultAction = !action->data().isValid();
        action->setChecked(isDefaultAction ? currentThemeName.isEmpty()
                                           : action->data().toString() == currentThemeName);
    }
}

void MainWindow::sltThemeAction(QAction *action)
{
    if (!action)
    {
        return;
    }

    if (!action->data().isValid())
    {
        const LaThemeResult result = LA_THEME_CLEAR();
        if (!result.success)
        {
            updateThemeMenuSelection();
        }
        return;
    }

    const QString themeName = action->data().toString();
    const LaThemeResult result = LA_THEME_APPLY(themeName);
    if (!result.success)
    {
        updateThemeMenuSelection();
    }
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
