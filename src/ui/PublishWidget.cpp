#include "ui/PublishWidget.h"
#include "ui_publishwidget.h"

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
#include <QComboBox>
#include <QUrl>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QRegularExpression>

#include "config/ConfigConstants.h"

PublishWidget::PublishWidget(QWidget *parent)
    : QWidget(parent)
    , m_ui(new Ui::PublishWidget)
    , m_timedPublishTimer(new QTimer(this))
{
    m_ui->setupUi(this);
    m_ui->targetLabel->hide();
    m_ui->publishTargetCombo->hide();
    m_ui->targetHintLabel->hide();

    m_timedPublishTimer->setSingleShot(false);

    connect(m_ui->publishButton, &QPushButton::clicked, this, &PublishWidget::sltPublishClicked);
    connect(m_ui->topicInput, &QLineEdit::returnPressed, this, &PublishWidget::sltPublishClicked);
    connect(m_ui->timedPublishButton, &QPushButton::toggled, this, &PublishWidget::sltTimedPublishToggled);
    connect(m_ui->timedIntervalSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, &PublishWidget::sltTimedIntervalChanged);
    connect(m_timedPublishTimer, &QTimer::timeout, this, &PublishWidget::sltTimedPublishTimeout);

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
    if (m_timedPublishTimer->isActive())
        m_timedPublishTimer->stop();
    if (m_ui->timedPublishButton->isChecked())
    {
        QSignalBlocker blocker(m_ui->timedPublishButton);
        m_ui->timedPublishButton->setChecked(false);
    }
    updateTimedPublishButtonText();
    m_lockedTimedTargets.clear();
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
    const QString previous = m_ui->publishTargetCombo->currentData().toString();
    QSignalBlocker blocker(m_ui->publishTargetCombo);
    m_ui->publishTargetCombo->clear();
    m_ui->publishTargetCombo->addItem(
        currentConnection.isEmpty() ? QStringLiteral("当前连接（无）")
                                    : QStringLiteral("当前连接：%1").arg(currentConnection),
        QStringLiteral("__current__"));
    m_ui->publishTargetCombo->addItem(QStringLiteral("所有在线连接（%1）").arg(onlineConnections.size()),
                                      QStringLiteral("__all__"));
    for (const QString &name : onlineConnections) m_ui->publishTargetCombo->addItem(name, name);
    const int index = m_ui->publishTargetCombo->findData(previous);
    m_ui->publishTargetCombo->setCurrentIndex(index >= 0 ? index : 0);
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
    if (!targets.isEmpty()) emit sigPublishRequested(targets, topic, payload, qos, retain);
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
        m_lockedTimedTargets = selectedTargets();
        if (m_lockedTimedTargets.isEmpty())
        {
            m_ui->timedPublishButton->setChecked(false);
            updateTimedPublishButtonText();
            return;
        }
        m_lockedTopic = topic;
        m_lockedPayload = payload;
        m_lockedQos = qos;
        m_lockedRetain = retain;
        m_remainingTimedPublishes = m_ui->sendCountSpinBox->value();
        m_timedPublishTimer->start(m_ui->timedIntervalSpinBox->value());
    }
    else
    {
        if (timedPublishTargetsCurrentConnection())
            sltStopTimedPublishing();
    }
    syncTimedPublishButtonState();
}

void PublishWidget::sltTimedIntervalChanged(int value)
{
    if (timedPublishTargetsCurrentConnection()) m_timedPublishTimer->start(value);
    Q_UNUSED(value);
}

void PublishWidget::sltTimedPublishTimeout()
{
    if (!m_lockedTimedTargets.isEmpty())
        emit sigPublishRequested(m_lockedTimedTargets, m_lockedTopic, m_lockedPayload,
                                 m_lockedQos, m_lockedRetain);
    if (m_remainingTimedPublishes > 0 && --m_remainingTimedPublishes == 0)
        sltStopTimedPublishing();
}

QStringList PublishWidget::selectedTargets() const
{
    const QString target = m_ui->publishTargetCombo->currentData().toString();
    if (target == QStringLiteral("__all__")) return m_onlineConnections;
    if (target == QStringLiteral("__current__"))
        return m_currentConnection.isEmpty() ? QStringList() : QStringList{m_currentConnection};
    return target.isEmpty() ? QStringList() : QStringList{target};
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
    if (!m_timedPublishTimer->isActive() || m_currentConnection.isEmpty())
        return false;
    return m_lockedTimedTargets.contains(m_currentConnection);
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
    if (topic.isEmpty()) return;

    QString payload = m_ui->payloadEditor->toPlainText();

    // 如果已经存在同名主题则更新。
    for (auto &s : m_savedTopics)
    {
        if (s.topic == topic)
        {
            s.payload = payload;
            saveSavedTopics();
            return;
        }
    }

    // 使用 topic 作为默认名称。
    QString name = topic;
    if (name.length() > 30) name = name.left(30) + QStringLiteral("...");

    m_savedTopics.append({name, topic, payload});
    m_ui->savedTopicsList->addItem(name);
    saveSavedTopics();
}

void PublishWidget::sltDeleteSavedTopicClicked()
{
    int row = m_ui->savedTopicsList->currentRow();
    if (row < 0 || row >= m_savedTopics.size()) return;

    delete m_ui->savedTopicsList->takeItem(row);
    m_savedTopics.removeAt(row);
    saveSavedTopics();
}

void PublishWidget::sltSavedTopicSelected(QListWidgetItem *item)
{
    int row = m_ui->savedTopicsList->row(item);
    if (row < 0 || row >= m_savedTopics.size()) return;

    const SavedTopic &s = m_savedTopics.at(row);
    m_ui->topicInput->setText(s.topic);
    m_ui->payloadEditor->setPlainText(s.payload);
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
            m_ui->savedTopicsList->addItem(name.isEmpty() ? topic : name);
        }
    }
    settings.endGroup();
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
}




