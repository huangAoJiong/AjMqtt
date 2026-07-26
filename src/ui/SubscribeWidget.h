#ifndef SUBSCRIBEWIDGET_H
#define SUBSCRIBEWIDGET_H

#include <QWidget>
#include <QHash>
#include <QStringList>

#include "domain/MessageRecord.h"

class MessageLogWidget;
class QTreeWidgetItem;

namespace Ui
{
class SubscribeWidget;
}

/**
 * @brief MQTT 订阅面板。
 *
 * 管理当前连接的订阅主题列表、订阅暂停状态和主题接收计数，并内嵌
 * MessageLogWidget 显示接收消息。
 */
class SubscribeWidget : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief 单条订阅计划。
     */
    struct SubscriptionPlan
    {
        QString topic;
        QString alias;
        int qos = 0;
        bool paused = false;
    };

    /**
     * @brief 构造订阅面板。
     *
     * @param parent Qt 父对象。
     */
    explicit SubscribeWidget(QWidget *parent = nullptr);

    /**
     * @brief 析构订阅面板并保存当前订阅计划。
     */
    ~SubscribeWidget() override;

    /**
     * @brief 获取全部订阅主题。
     *
     * @return 包含暂停主题在内的主题列表。
     */
    QStringList subscribedTopics() const;

    /**
     * @brief 获取当前处于启用状态的订阅主题。
     *
     * @return 未暂停的主题列表。
     */
    QStringList activeSubscribedTopics() const;

    /**
     * @brief 获取全部订阅计划。
     *
     * @return 当前订阅计划列表。
     */
    QList<SubscriptionPlan> subscriptionPlans() const;

    /**
     * @brief 添加一个订阅主题。
     *
     * @param topic MQTT 主题过滤器。
     * @param qos 订阅 QoS。
     */
    void addSubscribedTopic(const QString &topic, int qos = 0);

    /**
     * @brief 使用指定主题集合重置当前订阅列表。
     *
     * @param topics 连接配置中的默认订阅主题集合。
     * @param qos 默认订阅 QoS。
     */
    void resetSubscriptions(const QStringList &topics, int qos = 0);

    void mergeDefaultSubscriptions(const QStringList &topics, int qos = 0);

    /**
     * @brief 清空当前订阅列表。
     */
    void clearSubscriptions();

    /**
     * @brief 获取内嵌消息日志面板。
     *
     * @return 消息日志面板指针。
     */
    MessageLogWidget *messageLogWidget() const;

    /**
     * @brief 设置当前订阅面板所属连接名称。
     *
     * @param name 连接名称。
     */
    void setConnectionName(const QString &name);

public slots:
    /**
     * @brief 向内嵌消息日志面板添加消息。
     *
     * @param record 消息记录。
     */
    void sltAddMessage(const MessageRecord &record);

    /**
     * @brief 更新过滤控件可用连接列表。
     *
     * @param names 连接名称列表。
     */
    void sltUpdateConnectionNames(const QStringList &names);

signals:
    /**
     * @brief 请求订阅主题时发出。
     *
     * @param topic MQTT 主题过滤器。
     * @param qos 订阅 QoS。
     */
    void sigSubscribeRequested(const QString &topic, int qos);

    /**
     * @brief 请求取消订阅主题时发出。
     *
     * @param topic MQTT 主题过滤器。
     */
    void sigUnsubscribeRequested(const QString &topic);

    /**
     * @brief 订阅主题暂停状态变化时发出。
     *
     * @param topic MQTT 主题过滤器。
     * @param paused 是否暂停。
     * @param qos 订阅 QoS。
     */
    void sigSubscriptionPaused(const QString &topic, bool paused, int qos);

private slots:
    // 响应订阅按钮点击。
    void sltSubscribeClicked();

    // 响应取消订阅按钮点击。
    void sltUnsubscribeClicked();

    // 响应订阅列表当前项变化。
    void sltSubscribedItemChanged(QTreeWidgetItem *current, QTreeWidgetItem *previous);

    // 消息存储新增记录后更新主题计数。
    void sltStoreRecordAdded(const MessageRecord &record);

    // 显示订阅主题右键菜单。
    void sltSubscriptionContextMenu(const QPoint &position);

private:
    // 添加或更新订阅列表行。
    void addOrUpdateRow(const SubscriptionPlan &plan);

    // 设置指定主题的暂停状态。
    void setPaused(const QString &topic, bool paused);

    // 根据当前订阅选择更新日志过滤。
    void refreshFilterFromSelection();

    // 更新指定主题的接收计数显示。
    void updateTopicCountDisplay(const QString &topic);

    // 重置所有主题接收计数。
    void resetAllTopicCounts();

    // 缓存当前连接的主题计数。
    void cacheCurrentTopicCounts();

    // 加载当前连接的订阅计划。
    void loadPlans();

    // 保存当前连接的订阅计划。
    void savePlans() const;

    // 从列表项读取主题。
    QString topicForItem(const QTreeWidgetItem *item) const;

    // 订阅面板界面对象。
    Ui::SubscribeWidget *m_ui;

    // 当前订阅计划，key 为主题过滤器。
    QHash<QString, SubscriptionPlan> m_plans;

    // 当前主题接收计数。
    QHash<QString, int> m_topicCounts;

    // 按连接缓存主题接收计数，避免切换连接后计数显示归零。
    QHash<QString, QHash<QString, int>> m_topicCountsByConnection;

    // 当前连接名称。
    QString m_connectionName;
};

#endif // SUBSCRIBEWIDGET_H
