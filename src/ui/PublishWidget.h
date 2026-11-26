#ifndef PUBLISHWIDGET_H
#define PUBLISHWIDGET_H

#include <QHash>
#include <QWidget>
#include <QList>

class QTimer;
class QListWidgetItem;

namespace Ui
{
class PublishWidget;
}

/**
 * @brief MQTT 消息发布面板。
 *
 * 提供单次发布、定时发布、在线连接目标选择和已保存发布配置管理。
 * 定时发布会锁定开始时的目标连接和消息内容，避免切换连接后误发。
 */
class PublishWidget : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief 构造发布面板。
     *
     * @param parent Qt 父对象。
     */
    explicit PublishWidget(QWidget *parent = nullptr);

    /**
     * @brief 析构发布面板并保存工作区状态。
     */
    ~PublishWidget() override;

public slots:
    /**
     * @brief 停止当前定时发布任务。
     */
    void sltStopTimedPublishing();

    /**
     * @brief 更新当前可发布的在线连接目标。
     *
     * @param onlineConnections 已连接的连接名称列表。
     * @param currentConnection 当前选中的连接名称。
     */
    void sltUpdateConnectionTargets(const QStringList &onlineConnections, const QString &currentConnection);

signals:
    /**
     * @brief 请求发布消息时发出。
     *
     * @param targets 目标连接名称列表。
     * @param topic MQTT 主题名。
     * @param payload 消息负载。
     * @param qos 发布 QoS。
     * @param retain 是否保留消息。
     */
    void sigPublishRequested(const QStringList &targets, const QString &topic,
                             const QByteArray &payload, int qos, bool retain);

    void sigPublishLogRequested(const QStringList &targets, const QString &topic,
                                const QByteArray &payload, int qos, bool retain,
                                int count, int intervalMs, bool timed);

private slots:
    // 响应“发布”按钮点击。
    void sltPublishClicked();

    // 响应定时发布开关变化。
    void sltTimedPublishToggled(bool checked);

    // 响应定时发布间隔变化。
    void sltTimedIntervalChanged(int value);

    // 定时发布计时器到期处理。
    void sltTimedPublishTimeout();

    // 保存当前发布配置。
    void sltSaveTopicClicked();

    // 删除选中的已保存发布配置。
    void sltDeleteSavedTopicClicked();

    // 加载选中的已保存发布配置到界面。
    void sltSavedTopicSelected(QListWidgetItem *item);

    // 直接发布指定的已保存主题。
    void sltSendSavedTopic(int row);

private:
    // 更新定时发布按钮文本。
    void updateTimedPublishButtonText();

    // 同步定时发布按钮状态。
    void syncTimedPublishButtonState();

    // 判断锁定的定时发布目标是否包含当前连接。
    bool timedPublishTargetsCurrentConnection() const;

    QString timedPublishTaskKey(const QString &connectionName, const QString &savedName, const QString &topic) const;
    QString currentTimedPublishTaskKey() const;
    QString currentSavedTopicName() const;
    bool isTimedPublishTaskActive(const QString &taskKey) const;
    void stopTimedPublishTask(const QString &taskKey);
    void stopTimedPublishTasksForConnection(const QString &connectionName);
    void updateSavedTopicTimedStates();

    // 重建已保存主题的显示行和发送按钮。
    void rebuildSavedTopicsList();

    // 从界面收集发布请求参数。
    bool collectPublishRequest(QString *topic, QByteArray *payload, int *qos, bool *retain) const;

    // 获取当前选中的发布目标连接。
    QStringList selectedTargets() const;

    // 从 QSettings 加载已保存发布配置。
    void loadSavedTopics();

    // 保存已保存发布配置到 QSettings。
    void saveSavedTopics();

    // 保存当前发布工作区内容。
    void saveWorkspace();

    // 加载当前连接对应的发布工作区内容。
    void loadWorkspace();

    // 生成当前连接的工作区持久化键。
    QString workspaceKey() const;

    // 已保存发布配置项。
    struct SavedTopic
    {
        QString name;
        QString topic;
        QString payload;
    };

    struct TimedPublishTask
    {
        QTimer *timer = nullptr;
        QString connectionName;
        QString savedName;
        QString topic;
        QByteArray payload;
        int qos = 0;
        bool retain = false;
        int remaining = 0;
    };

    // 发布面板界面对象。
    Ui::PublishWidget *m_ui;

    // 定时发布计时器。
    // 已保存发布配置列表。
    QList<SavedTopic> m_savedTopics;

    // 当前在线连接列表。
    QStringList m_onlineConnections;

    // 当前选中连接名称。
    QString m_currentConnection;

    // 定时发布任务，key 为连接名和 MQTT topic 的组合。
    QHash<QString, TimedPublishTask> m_timedPublishTasks;
};

#endif // PUBLISHWIDGET_H
