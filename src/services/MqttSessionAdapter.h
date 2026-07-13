#ifndef MQTTSESSIONADAPTER_H
#define MQTTSESSIONADAPTER_H

#include "domain/IMqttSessionAdapter.h"

#include <QList>
#include <QStringList>

class QThread;
class MqttWorker;

/**
 * @brief 基于 Qt MQTT 的主线程会话适配器。
 *
 * 该类运行在主线程，内部通过 MqttWorker 将实际 MQTT 网络 I/O 转发到
 * 专用工作线程，避免网络读写阻塞 UI。它同时维护期望订阅列表，连接成功后
 * 会自动把本地缓存的订阅重新提交给工作线程。
 */
class MqttSessionAdapter : public IMqttSessionAdapter
{
    Q_OBJECT

public:
    /**
     * @brief 构造 MQTT 会话适配器并启动工作线程。
     *
     * @param parent Qt 父对象。
     */
    explicit MqttSessionAdapter(QObject *parent = nullptr);

    /**
     * @brief 析构适配器并停止工作线程。
     */
    ~MqttSessionAdapter() override;

    /**
     * @brief 获取当前会话状态。
     *
     * @return 当前 MQTT 会话状态。
     */
    State state() const override;

    /**
     * @brief 获取当前连接配置。
     *
     * @return 当前连接配置。
     */
    ConnectionProfile profile() const override;

    /**
     * @brief 获取当前会话维护的订阅主题列表。
     *
     * @return 订阅主题过滤器列表。
     */
    QStringList subscriptions() const;

public slots:
    /**
     * @brief 按指定配置连接 Broker。
     *
     * @param profile MQTT 连接配置。
     */
    void sltConnect(const ConnectionProfile &profile) override;

    /**
     * @brief 断开当前 Broker 连接。
     */
    void sltDisconnect() override;

    /**
     * @brief 订阅指定主题过滤器。
     *
     * @param topic MQTT 主题过滤器。
     * @param qos 订阅 QoS。
     */
    void sltSubscribe(const QString &topic, int qos = 0) override;

    /**
     * @brief 取消订阅指定主题过滤器。
     *
     * @param topic MQTT 主题过滤器。
     */
    void sltUnsubscribe(const QString &topic) override;

    /**
     * @brief 向 Broker 发布消息。
     *
     * @param topic MQTT 主题名。
     * @param payload 消息负载。
     * @param qos 发布 QoS。
     * @param retain 是否保留消息。
     */
    void sltPublish(
        const QString &topic,
        const QByteArray &payload,
        int qos = 0,
        bool retain = false
    ) override;

private:
    // 当前会话内保存的订阅信息。
    struct SubscriptionInfo
    {
        // 订阅主题过滤器。
        QString topic;

        // 订阅 QoS。
        int qos = 0;
    };

    // 更新状态并发出状态变更信号。
    void setState(State newState);

    // 工作线程连接成功回调。
    void sltWorkerConnected();

    // 工作线程断开回调。
    void sltWorkerDisconnected();

    // 工作线程错误回调。
    void sltWorkerError(MqttErrorCode code, const QString &description);

    // 工作线程收到消息回调。
    void sltWorkerMessageReceived(const QByteArray &payload, const QString &topic);

private:
    // 当前连接配置。
    ConnectionProfile m_profile;

    // 当前会话状态。
    State m_state = State::Disconnected;

    // 动态订阅与默认订阅的统一缓存。
    QList<SubscriptionInfo> m_subscriptions;

    // 工作线程对象。
    QThread *m_workerThread = nullptr;

    // MQTT 网络工作器，运行在工作线程中。
    MqttWorker *m_worker = nullptr;
};

#endif // MQTTSESSIONADAPTER_H
