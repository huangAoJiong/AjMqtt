#ifndef IMQTTSESSIONADAPTER_H
#define IMQTTSESSIONADAPTER_H

#include <QObject>
#include <QString>
#include <QByteArray>

#include "domain/ConnectionProfile.h"
#include "domain/MessageRecord.h"
#include "domain/MqttError.h"

/**
 * @brief MQTT 会话适配器抽象接口。
 *
 * 屏蔽 Qt MQTT 的底层实现细节，为 UI 层提供统一的连接、断开、
 * 订阅、取消订阅和发布能力，并通过 Qt 信号上报状态、消息和错误。
 */
class IMqttSessionAdapter : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief MQTT 会话状态。
     */
    enum class State
    {
        Disconnected,
        Connecting,
        Connected,
        Disconnecting
    };

public:
    /**
     * @brief 构造 MQTT 会话适配器接口对象。
     *
     * @param parent Qt 父对象。
     */
    explicit IMqttSessionAdapter(QObject *parent = nullptr);

    /**
     * @brief 析构 MQTT 会话适配器接口对象。
     */
    virtual ~IMqttSessionAdapter() = default;

    /**
     * @brief 获取当前连接状态。
     *
     * @return 当前 MQTT 会话状态。
     */
    virtual State state() const = 0;

    /**
     * @brief 获取当前连接配置。
     *
     * @return 当前会话使用的连接配置。
     */
    virtual ConnectionProfile profile() const = 0;

public slots:
    /**
     * @brief 使用指定配置连接 Broker。
     *
     * @param profile MQTT 连接配置。
     */
    virtual void sltConnect(const ConnectionProfile &profile) = 0;

    /**
     * @brief 断开当前 Broker 连接。
     */
    virtual void sltDisconnect() = 0;

    /**
     * @brief 订阅指定主题过滤器。
     *
     * @param topic MQTT 主题过滤器。
     * @param qos 订阅 QoS。
     */
    virtual void sltSubscribe(const QString &topic, int qos = 0) = 0;

    /**
     * @brief 取消订阅指定主题过滤器。
     *
     * @param topic MQTT 主题过滤器。
     */
    virtual void sltUnsubscribe(const QString &topic) = 0;

    /**
     * @brief 发布 MQTT 消息。
     *
     * @param topic MQTT 主题名。
     * @param payload 消息负载。
     * @param qos 发布 QoS。
     * @param retain 是否保留消息。
     */
    virtual void sltPublish(
        const QString &topic,
        const QByteArray &payload,
        int qos = 0,
        bool retain = false
    ) = 0;

signals:
    /**
     * @brief 连接状态发生变化时发出。
     *
     * @param newState 新的连接状态。
     */
    void sigStateChanged(IMqttSessionAdapter::State newState);

    /**
     * @brief 收到 MQTT 消息时发出。
     *
     * @param record 消息记录。
     */
    void sigMessageReceived(const MessageRecord &record);

    /**
     * @brief 发生错误时发出。
     *
     * @param code 错误码。
     * @param description 错误描述。
     */
    void sigErrorOccurred(MqttErrorCode code, const QString &description);
};

#endif // IMQTTSESSIONADAPTER_H
