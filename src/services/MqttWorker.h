#ifndef MQTTWORKER_H
#define MQTTWORKER_H

#include <QObject>
#include <QString>
#include <QByteArray>
#include "QMqttClient"

#include "domain/ConnectionProfile.h"
#include "domain/MqttError.h"

class QMqttTopicName;

/**
 * @brief MQTT 网络工作线程封装。
 *
 * 该对象应通过 moveToThread 迁移到专用工作线程。所有 MQTT 网络 I/O、
 * 协议处理和底层 Qt MQTT 回调均在工作线程中完成，再通过跨线程信号
 * 通知主线程适配器。
 */
class MqttWorker : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 构造工作线程对象。
     *
     * @param parent Qt 父对象。
     */
    explicit MqttWorker(QObject *parent = nullptr);

    /**
     * @brief 析构工作线程对象并释放 MQTT 客户端资源。
     */
    ~MqttWorker() override;

public slots:
    /**
     * @brief 连接 Broker。
     *
     * @param profile MQTT 连接配置。
     */
    void sltConnect(const ConnectionProfile &profile);

    /**
     * @brief 断开 Broker 连接。
     */
    void sltDisconnect();

    /**
     * @brief 发布 MQTT 消息。
     *
     * @param topic MQTT 主题名。
     * @param payload 消息负载。
     * @param qos 发布 QoS。
     * @param retain 是否保留消息。
     */
    void sltPublish(const QString &topic, const QByteArray &payload, int qos, bool retain);

    /**
     * @brief 订阅 MQTT 主题过滤器。
     *
     * @param topic MQTT 主题过滤器。
     * @param qos 订阅 QoS。
     */
    void sltSubscribe(const QString &topic, int qos);

    /**
     * @brief 取消订阅 MQTT 主题过滤器。
     *
     * @param topic MQTT 主题过滤器。
     */
    void sltUnsubscribe(const QString &topic);

    /**
     * @brief 强制清理 MQTT 客户端。
     */
    void sltCancel();

signals:
    /**
     * @brief Broker 连接成功后发出。
     */
    void sigConnected();

    /**
     * @brief Broker 断开后发出。
     */
    void sigDisconnected();

    /**
     * @brief 连接或运行中发生错误时发出。
     *
     * @param code 错误码。
     * @param description 错误描述。
     */
    void sigConnectionErrorOccurred(MqttErrorCode code, const QString &description);

    /**
     * @brief 收到 MQTT 消息时发出。
     *
     * @param payload 消息负载。
     * @param topic 消息主题。
     */
    void sigMessageReceived(const QByteArray &payload, const QString &topic);

private slots:
    // 处理 Qt MQTT 状态变化。
    void sltClientStateChanged(QMqttClient::ClientState state);

    // 处理 Qt MQTT 错误变化。
    void sltClientErrorChanged(QMqttClient::ClientError error);

    // 处理底层消息到达。
    void sltClientMessageReceived(const QByteArray &payload, const QMqttTopicName &topic);

private:
    // 当前连接使用的 MQTT 客户端。
    QMqttClient *m_client = nullptr;
};

#endif // MQTTWORKER_H
