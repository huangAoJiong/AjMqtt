#include "ui/PublishWidget.h"
#include "ui_PublishWidget.h"
#include "SaveSubTopicDlg.h"

#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTimer>
#include <QSettings>
#include <QListWidgetItem>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QWidget>

#include "config/ConfigConstants.h"

PublishWidget::PublishWidget(QWidget *parent)
    : QWidget(parent)
    , m_ui(new Ui::PublishWidget)
{
    m_ui->setupUi(this);

    connect(m_ui->publishButton, &QPushButton::clicked, this, &PublishWidget::sltPublishClicked);
    connect(m_ui->topicInput, &QLineEdit::returnPressed, this, &PublishWidget::sltPublishClicked);
    connect(m_ui->topicInput, &QLineEdit::textChanged, this, [this]() { syncTimedPublishButtonState(); });
    connect(m_ui->timedPublishButton, &QPushButton::toggled, this, &PublishWidget::sltTimedPublishToggled);
    connect(m_ui->timedIntervalSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, &PublishWidget::sltTimedIntervalChanged);

    // 已保存发布配置列表。
    connect(m_ui->saveTopicButton, &QPushButton::clicked, this, &PublishWidget::sltSaveTopicClicked);
    connect(m_ui->deleteSavedTopicButton, &QPushButton::clicked, this, &PublishWidget::sltDeleteSavedTopicClicked);
    connect(m_ui->savedTopicsList, &QListWidget::itemClicked, this, &PublishWidget::sltSavedTopicSelected);

    m_ui->editorSplitter->setStretchFactor(0, 0);
    m_ui->editorSplitter->setStretchFactor(1, 1);
    m_ui->editorSplitter->setSizes({140, 400});

    updateTimedPublishButtonText();
    loadSavedTopics();
}

PublishWidget::~PublishWidget()
{
    saveWorkspace();
    delete m_ui;
}

void PublishWidget::sltStopTimedPublishing()
{
    if (m_currentConnection.isEmpty())
    {
        const auto keys = m_timedPublishTasks.keys();
        for (const QString &key : keys)
            stopTimedPublishTask(key);
    }
    else
    {
        stopTimedPublishTasksForConnection(m_currentConnection);
    }
    if (m_ui->timedPublishButton->isChecked())
    {
        QSignalBlocker blocker(m_ui->timedPublishButton);
        m_ui->timedPublishButton->setChecked(false);
    }
    updateTimedPublishButtonText();
    syncTimedPublishButtonState();
}

void PublishWidget::sltUpdateConnectionTargets(const QStringList &onlineConnections,
                                            const QString &currentConnection)
{
    const bool changed = m_currentConnection != currentConnection;
    if (changed)
    {
        saveWorkspace();
    }
    m_onlineConnections = onlineConnections;
    m_currentConnection = currentConnection;
    if (changed)
        loadWorkspace();
    syncTimedPublishButtonState();
}

// 发布相关。

void PublishWidget::sltPublishClicked()
{
    QString topic; QByteArray payload; int qos = 0; bool retain = false;
    if (!collectPublishRequest(&topic, &payload, &qos, &retain)) return;
    const QStringList targets = selectedTargets();
    if (!targets.isEmpty())
    {
        emit sigPublishRequested(targets, topic, payload, qos, retain);
        emit sigPublishLogRequested(targets, topic, payload, qos, retain, 1, 0, false);
    }
}

void PublishWidget::sltTimedPublishToggled(bool checked)
{
    if (checked)
    {
        QString topic; QByteArray payload; int qos = 0; bool retain = false;
        if (!collectPublishRequest(&topic, &payload, &qos, &retain))
        {
            m_ui->timedPublishButton->setChecked(false);
            updateTimedPublishButtonText();
            return;
        }
        const QStringList targets = selectedTargets();
        if (targets.isEmpty())
        {
            m_ui->timedPublishButton->setChecked(false);
            updateTimedPublishButtonText();
            return;
        }
        const QString savedName = currentSavedTopicName();
        const QString taskKey = timedPublishTaskKey(m_currentConnection, savedName, topic);
        TimedPublishTask task = m_timedPublishTasks.value(taskKey);
        if (!task.timer)
        {
            task.timer = new QTimer(this);
            task.timer->setSingleShot(false);
            connect(task.timer, &QTimer::timeout, this, &PublishWidget::sltTimedPublishTimeout);
        }
        task.connectionName = m_currentConnection;
        task.savedName = savedName;
        task.topic = topic;
        task.payload = payload;
        task.qos = qos;
        task.retain = retain;
        task.remaining = m_ui->sendCountSpinBox->value();
        task.timer->start(m_ui->timedIntervalSpinBox->value());
        m_timedPublishTasks.insert(taskKey, task);
        updateSavedTopicTimedStates();
        emit sigPublishLogRequested(targets, topic, payload, qos, retain,
                                    task.remaining, m_ui->timedIntervalSpinBox->value(), true);
    }
    else
    {
        const QString taskKey = currentTimedPublishTaskKey();
        if (isTimedPublishTaskActive(taskKey))
            stopTimedPublishTask(taskKey);
    }
    syncTimedPublishButtonState();
}

void PublishWidget::sltTimedIntervalChanged(int value)
{
    auto it = m_timedPublishTasks.find(currentTimedPublishTaskKey());
    if (it != m_timedPublishTasks.end() && it.value().timer && it.value().timer->isActive())
        it.value().timer->start(value);
}

void PublishWidget::sltTimedPublishTimeout()
{
    auto *timer = qobject_cast<QTimer *>(sender());
    if (!timer) return;
    for (auto it = m_timedPublishTasks.begin(); it != m_timedPublishTasks.end(); ++it)
    {
        TimedPublishTask &task = it.value();
        if (task.timer != timer) continue;

        emit sigPublishRequested(QStringList{task.connectionName}, task.topic, task.payload,
                                 task.qos, task.retain);
        if (task.remaining > 0 && --task.remaining == 0)
        {
            const QString taskKey = it.key();
            stopTimedPublishTask(taskKey);
            syncTimedPublishButtonState();
        }
        return;
    }
}

QStringList PublishWidget::selectedTargets() const
{
    if (m_currentConnection.isEmpty() || !m_onlineConnections.contains(m_currentConnection))
        return QStringList();
    return QStringList{m_currentConnection};
}

void PublishWidget::updateTimedPublishButtonText()
{
    m_ui->timedPublishButton->setText(m_ui->timedPublishButton->isChecked()
        ? QStringLiteral("停止定时") : QStringLiteral("开始定时"));
}

void PublishWidget::syncTimedPublishButtonState()
{
    const bool checked = timedPublishTargetsCurrentConnection();
    QSignalBlocker blocker(m_ui->timedPublishButton);
    m_ui->timedPublishButton->setChecked(checked);
    updateTimedPublishButtonText();
}

bool PublishWidget::timedPublishTargetsCurrentConnection() const
{
    return isTimedPublishTaskActive(currentTimedPublishTaskKey());
}

QString PublishWidget::timedPublishTaskKey(const QString &connectionName, const QString &savedName, const QString &topic) const
{
    if (connectionName.isEmpty() || topic.trimmed().isEmpty())
    {
        return QString();
    }

    const QString identity = savedName.trimmed().isEmpty()
        ? QStringLiteral("topic:%1").arg(topic.trimmed())
        : QStringLiteral("saved:%1").arg(savedName.trimmed());
    return QStringLiteral("%1\n%2").arg(connectionName, identity);
}

QString PublishWidget::currentTimedPublishTaskKey() const
{
    return timedPublishTaskKey(m_currentConnection, currentSavedTopicName(), m_ui->topicInput->text());
}

QString PublishWidget::currentSavedTopicName() const
{
    const int row = m_ui->savedTopicsList->currentRow();
    if (row < 0 || row >= m_savedTopics.size())
    {
        return QString();
    }

    const SavedTopic &savedTopic = m_savedTopics.at(row);
    if (savedTopic.topic.trimmed() != m_ui->topicInput->text().trimmed()
        || savedTopic.payload != m_ui->payloadEditor->toPlainText())
    {
        return QString();
    }

    return savedTopic.name;
}

bool PublishWidget::isTimedPublishTaskActive(const QString &taskKey) const
{
    const auto it = m_timedPublishTasks.constFind(taskKey);
    return it != m_timedPublishTasks.constEnd()
        && it.value().timer
        && it.value().timer->isActive();
}

void PublishWidget::stopTimedPublishTask(const QString &taskKey)
{
    auto it = m_timedPublishTasks.find(taskKey);
    if (it == m_timedPublishTasks.end())
        return;
    if (it.value().timer)
    {
        it.value().timer->stop();
        it.value().timer->deleteLater();
    }
    m_timedPublishTasks.erase(it);
    updateSavedTopicTimedStates();
}

void PublishWidget::stopTimedPublishTasksForConnection(const QString &connectionName)
{
    const auto keys = m_timedPublishTasks.keys();
    for (const QString &key : keys)
    {
        const auto it = m_timedPublishTasks.constFind(key);
        if (it != m_timedPublishTasks.constEnd() && it.value().connectionName == connectionName)
        {
            stopTimedPublishTask(key);
        }
    }
}

void PublishWidget::updateSavedTopicTimedStates()
{
    for (int i = 0; i < m_ui->savedTopicsList->count() && i < m_savedTopics.size(); ++i)
    {
        QListWidgetItem *item = m_ui->savedTopicsList->item(i);
        if (!item)
        {
            continue;
        }

        const SavedTopic &savedTopic = m_savedTopics.at(i);
        const bool active = isTimedPublishTaskActive(timedPublishTaskKey(m_currentConnection, savedTopic.name, savedTopic.topic));
        QLabel *nameLabel = m_ui->savedTopicsList->itemWidget(item)
            ? m_ui->savedTopicsList->itemWidget(item)->findChild<QLabel *>(QStringLiteral("savedTopicName"))
            : nullptr;
        if (nameLabel)
        {
            nameLabel->setText(active
                ? QStringLiteral("● %1").arg(savedTopic.name)
                : savedTopic.name);
        }
        QFont font = item->font();
        font.setBold(active);
        item->setFont(font);
    }
}

bool PublishWidget::collectPublishRequest(QString *topic, QByteArray *payload, int *qos, bool *retain) const
{
    if (!topic || !payload || !qos || !retain) return false;
    *topic = m_ui->topicInput->text().trimmed();
    if (topic->isEmpty()) return false;
    const QString input = m_ui->payloadEditor->toPlainText();
    switch (m_ui->payloadFormatCombo->currentIndex())
    {
        case 1:
        {
            QJsonParseError error;
            const QJsonDocument doc = QJsonDocument::fromJson(input.toUtf8(), &error);
            if (error.error != QJsonParseError::NoError || doc.isNull()) return false;
            *payload = doc.toJson(QJsonDocument::Compact);
            break;
        }
        case 2:
        {
            QString hex = input;
            hex.remove(QRegularExpression(QStringLiteral("[\\s,:;-]")));
            if (hex.isEmpty() || hex.size() % 2 != 0 ||
                QRegularExpression(QStringLiteral("[^0-9A-Fa-f]")).match(hex).hasMatch()) return false;
            *payload = QByteArray::fromHex(hex.toLatin1());
            break;
        }
        case 3: *payload = QByteArray::fromBase64(input.toLatin1()); break;
        default: *payload = input.toUtf8(); break;
    }
    *qos = m_ui->publishQosCombo->currentIndex();
    *retain = m_ui->retainCheck->isChecked();
    return true;
}

// 已保存发布配置。

void PublishWidget::sltSaveTopicClicked()
{    
    QString topic = m_ui->topicInput->text().trimmed();
    if (topic.isEmpty())
    {
//        QMessageLogg
        return;
    }


    SaveSubTopicDlg saveDlg;
    const int currentRow = m_ui->savedTopicsList->currentRow();
    if (currentRow >= 0 && currentRow < m_savedTopics.size())
    {
        saveDlg.setName(m_savedTopics.at(currentRow).name);
    }
    if (!saveDlg.exec())
    {
        return;
    }
    QString name = saveDlg.getName();

    QString payload = m_ui->payloadEditor->toPlainText();

    // 如果已经存在同名主题则更新。
    for (auto &s : m_savedTopics)
    {
        if (s.name == name)
        {
            s.topic = topic;
            s.payload = payload;
            saveSavedTopics();
            rebuildSavedTopicsList();
            return;
        }
    }

    // 使用 topic 作为默认名称。
//    QString name = topic;
    if (name.length() > 30) name = name.left(30) + QStringLiteral("...");

    m_savedTopics.append({name, topic, payload});
    rebuildSavedTopicsList();
    saveSavedTopics();
    updateSavedTopicTimedStates();
}

void PublishWidget::sltDeleteSavedTopicClicked()
{
    int row = m_ui->savedTopicsList->currentRow();
    if (row < 0 || row >= m_savedTopics.size()) return;

    stopTimedPublishTask(timedPublishTaskKey(m_currentConnection, m_savedTopics.at(row).name, m_savedTopics.at(row).topic));
    delete m_ui->savedTopicsList->takeItem(row);
    m_savedTopics.removeAt(row);
    saveSavedTopics();
    updateSavedTopicTimedStates();
}

void PublishWidget::sltSavedTopicSelected(QListWidgetItem *item)
{
    int row = m_ui->savedTopicsList->row(item);
    if (row < 0 || row >= m_savedTopics.size()) return;

    const SavedTopic &s = m_savedTopics.at(row);
    m_ui->topicInput->setText(s.topic);
    m_ui->payloadEditor->setPlainText(s.payload);
    syncTimedPublishButtonState();
}

void PublishWidget::sltSendSavedTopic(int row)
{
    if (row < 0 || row >= m_savedTopics.size())
    {
        return;
    }

    const QStringList targets = selectedTargets();
    if (targets.isEmpty())
    {
        return;
    }

    const SavedTopic &savedTopic = m_savedTopics.at(row);
    const int qos = m_ui->publishQosCombo->currentIndex();
    const bool retain = m_ui->retainCheck->isChecked();
    const QByteArray payload = savedTopic.payload.toUtf8();
    emit sigPublishRequested(targets, savedTopic.topic, payload, qos, retain);
    emit sigPublishLogRequested(targets, savedTopic.topic, payload, qos, retain, 1, 0, false);
}

void PublishWidget::rebuildSavedTopicsList()
{
    m_ui->savedTopicsList->clear();
    for (int row = 0; row < m_savedTopics.size(); ++row)
    {
        const SavedTopic &savedTopic = m_savedTopics.at(row);
        auto *item = new QListWidgetItem(m_ui->savedTopicsList);
        item->setSizeHint(QSize(100, 30));

        auto *rowWidget = new QWidget(m_ui->savedTopicsList);
        auto *rowLayout = new QHBoxLayout(rowWidget);
        rowLayout->setContentsMargins(4, 0, 4, 0);
        auto *nameLabel = new QLabel(savedTopic.name, rowWidget);
        nameLabel->setObjectName(QStringLiteral("savedTopicName"));
        nameLabel->setToolTip(savedTopic.topic);
        nameLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
        auto *sendButton = new QPushButton(QStringLiteral("发送"), rowWidget);
        sendButton->setFixedWidth(48);
        rowLayout->addWidget(nameLabel, 1);
        rowLayout->addWidget(sendButton);
        m_ui->savedTopicsList->setItemWidget(item, rowWidget);
        connect(sendButton, &QPushButton::clicked, this, [this, row]()
        {
            m_ui->savedTopicsList->setCurrentRow(row);
            sltSendSavedTopic(row);
        });
    }
    updateSavedTopicTimedStates();
}

void PublishWidget::loadSavedTopics()
{
    if (m_currentConnection.isEmpty()) return;
    QSettings settings(ConfigConstants::kOrgName, ConfigConstants::kAppName);
    settings.beginGroup(workspaceKey());
    int count = settings.value(QStringLiteral("templates/count"), 0).toInt();

    m_savedTopics.clear();
    m_ui->savedTopicsList->clear();

    for (int i = 0; i < count; ++i)
    {
        QString name    = settings.value(QStringLiteral("templates/%1/name").arg(i)).toString();
        QString topic   = settings.value(QStringLiteral("templates/%1/topic").arg(i)).toString();
        QString payload = settings.value(QStringLiteral("templates/%1/payload").arg(i)).toString();

        if (!topic.isEmpty())
        {
            m_savedTopics.append({name.isEmpty() ? topic : name, topic, payload});
        }
    }
    settings.endGroup();
    rebuildSavedTopicsList();
}

void PublishWidget::saveSavedTopics()
{
    QSettings settings(ConfigConstants::kOrgName, ConfigConstants::kAppName);
    if (m_currentConnection.isEmpty()) return;
    settings.beginGroup(workspaceKey());
    settings.setValue(QStringLiteral("templates/count"), m_savedTopics.size());

    for (int i = 0; i < m_savedTopics.size(); ++i)
    {
        settings.setValue(QStringLiteral("templates/%1/name").arg(i), m_savedTopics[i].name);
        settings.setValue(QStringLiteral("templates/%1/topic").arg(i), m_savedTopics[i].topic);
        settings.setValue(QStringLiteral("templates/%1/payload").arg(i), m_savedTopics[i].payload);
    }
    settings.endGroup();
}

QString PublishWidget::workspaceKey() const
{
    return QStringLiteral("workspaces/%1/publish")
        .arg(QString::fromLatin1(QUrl::toPercentEncoding(m_currentConnection)));
}

void PublishWidget::saveWorkspace()
{
    if (m_currentConnection.isEmpty()) return;
    QSettings s(ConfigConstants::kOrgName, ConfigConstants::kAppName);
    s.beginGroup(workspaceKey());
    s.setValue(QStringLiteral("topic"), m_ui->topicInput->text());
    s.setValue(QStringLiteral("payload"), m_ui->payloadEditor->toPlainText());
    s.setValue(QStringLiteral("qos"), m_ui->publishQosCombo->currentIndex());
    s.setValue(QStringLiteral("retain"), m_ui->retainCheck->isChecked());
    s.setValue(QStringLiteral("interval"), m_ui->timedIntervalSpinBox->value());
    s.setValue(QStringLiteral("format"), m_ui->payloadFormatCombo->currentIndex());
    s.setValue(QStringLiteral("count"), m_ui->sendCountSpinBox->value());
    s.endGroup();
    saveSavedTopics();
}

void PublishWidget::loadWorkspace()
{
    QSignalBlocker topicBlocker(m_ui->topicInput);
    QSignalBlocker payloadBlocker(m_ui->payloadEditor);
    QSignalBlocker qosBlocker(m_ui->publishQosCombo);
    QSignalBlocker retainBlocker(m_ui->retainCheck);
    QSignalBlocker intervalBlocker(m_ui->timedIntervalSpinBox);
    QSignalBlocker formatBlocker(m_ui->payloadFormatCombo);
    QSignalBlocker countBlocker(m_ui->sendCountSpinBox);

    m_savedTopics.clear();
    m_ui->savedTopicsList->clear();
    if (m_currentConnection.isEmpty())
    {
        m_ui->topicInput->clear();
        m_ui->payloadEditor->clear();
        return;
    }
    QSettings s(ConfigConstants::kOrgName, ConfigConstants::kAppName);
    s.beginGroup(workspaceKey());
    m_ui->topicInput->setText(s.value(QStringLiteral("topic")).toString());
    m_ui->payloadEditor->setPlainText(s.value(QStringLiteral("payload")).toString());
    m_ui->publishQosCombo->setCurrentIndex(qBound(0, s.value(QStringLiteral("qos"), 0).toInt(), 2));
    m_ui->retainCheck->setChecked(s.value(QStringLiteral("retain"), false).toBool());
    m_ui->timedIntervalSpinBox->setValue(s.value(QStringLiteral("interval"), 1000).toInt());
    m_ui->payloadFormatCombo->setCurrentIndex(qBound(0, s.value(QStringLiteral("format"), 0).toInt(), 3));
    m_ui->sendCountSpinBox->setValue(s.value(QStringLiteral("count"), 0).toInt());
    s.endGroup();
    loadSavedTopics();
    syncTimedPublishButtonState();
}
