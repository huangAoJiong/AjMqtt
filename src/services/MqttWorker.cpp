#include "services/MqttWorker.h"

#include <QMqttClient>
#include <QMqttSubscription>
#include <QMqttTopicFilter>
#include <QMqttTopicName>

MqttWorker::MqttWorker(QObject *parent)
    : QObject(parent)
{
}

MqttWorker::~MqttWorker()
{
    sltCancel();
}

void MqttWorker::sltConnect(const ConnectionProfile &profile)
{
    sltCancel();

    m_client = new QMqttClient();
    m_client->setHostname(profile.m_host);
    m_client->setPort(profile.m_port);
    m_client->setProtocolVersion(QMqttClient::MQTT_3_1_1);
    m_client->setCleanSession(profile.m_cleanSession);
    m_client->setKeepAlive(static_cast<quint16>(profile.m_keepAlive));

    if (!profile.m_userName.isEmpty())
    {
        m_client->setUsername(profile.m_userName);
    }

    if (!profile.m_password.isEmpty())
    {
        m_client->setPassword(profile.m_password);
    }

    if (!profile.m_clientId.isEmpty())
    {
        m_client->setClientId(profile.m_clientId);
    }

    QObject::connect(m_client, &QMqttClient::stateChanged,
                     this, &MqttWorker::sltClientStateChanged);
    QObject::connect(m_client, &QMqttClient::errorChanged,
                     this, &MqttWorker::sltClientErrorChanged);
    QObject::connect(m_client, &QMqttClient::messageReceived,
                     this, &MqttWorker::sltClientMessageReceived);

    m_client->connectToHost();
}

void MqttWorker::sltDisconnect()
{
    if (m_client)
    {
        m_client->disconnectFromHost();
    }
}

void MqttWorker::sltPublish(
    const QString &topic,
    const QByteArray &payload,
    int qos,
    bool retain)
{
    if (!m_client || m_client->state() != QMqttClient::Connected)
    {
        emit sigConnectionErrorOccurred(MqttErrorCode::NotConnected,
                                     QStringLiteral("MQTT 鏈繛鎺ワ紝鍙戝竷澶辫触"));
        return;
    }

    const qint32 messageId = m_client->publish(
        QMqttTopicName(topic),
        payload,
        static_cast<quint8>(qos),
        retain
    );
    if (messageId < 0)
    {
        emit sigConnectionErrorOccurred(MqttErrorCode::NetworkError,
                                        QStringLiteral("消息未能提交到 MQTT 客户端"));
    }
}

void MqttWorker::sltSubscribe(const QString &topic, int qos)
{
    if (!m_client || m_client->state() != QMqttClient::Connected)
    {
        return;
    }

    QMqttSubscription *brokerSubscription = m_client->subscribe(
        QMqttTopicFilter(topic),
        static_cast<quint8>(qos)
    );

    if (!brokerSubscription)
        emit sigConnectionErrorOccurred(MqttErrorCode::NetworkError,
                                     QStringLiteral("Broker 璁㈤槄璇锋眰鎻愪氦澶辫触锛?1").arg(topic));
}

void MqttWorker::sltUnsubscribe(const QString &topic)
{
    if (!m_client)
    {
        return;
    }

    m_client->unsubscribe(QMqttTopicFilter(topic));
}

void MqttWorker::sltCancel()
{
    if (!m_client)
    {
        return;
    }

    QObject::disconnect(m_client, nullptr, this, nullptr);
    m_client->disconnectFromHost();
    delete m_client;
    m_client = nullptr;
}

void MqttWorker::sltClientStateChanged(QMqttClient::ClientState state)
{
    switch (state)
    {
        case QMqttClient::Connected:
            emit sigConnected();
            break;

        case QMqttClient::Disconnected:
            emit sigDisconnected();
            break;

        default:
            break;
    }
}

void MqttWorker::sltClientErrorChanged(QMqttClient::ClientError error)
{
    if (error == QMqttClient::NoError)
    {
        return;
    }

    MqttErrorCode code = MqttErrorCode::UnknownError;
    QString description = QStringLiteral("Qt MQTT 客户端发生未知错误");

    switch (error)
    {
        case QMqttClient::InvalidProtocolVersion:
            code = MqttErrorCode::ConnectionFailed;
            description = QStringLiteral("Broker 不接受当前协议版本");
            break;

        case QMqttClient::IdRejected:
            code = MqttErrorCode::ConnectionFailed;
            description = QStringLiteral("客户端 ID 不合法");
            break;

        case QMqttClient::ServerUnavailable:
            code = MqttErrorCode::ConnectionFailed;
            description = QStringLiteral("Broker 当前不可用");
            break;

        case QMqttClient::BadUsernameOrPassword:
            code = MqttErrorCode::AuthenticationFailed;
            description = QStringLiteral("用户名或密码不合法");
            break;

        case QMqttClient::NotAuthorized:
            code = MqttErrorCode::AuthenticationFailed;
            description = QStringLiteral("Broker 拒绝当前连接授权");
            break;

        case QMqttClient::TransportInvalid:
            code = MqttErrorCode::NetworkError;
            description = QStringLiteral("底层传输连接异常中断");
            break;

        case QMqttClient::ProtocolViolation:
            code = MqttErrorCode::ConnectionFailed;
            description = QStringLiteral("MQTT 协议发生违规，连接已关闭");
            break;

        case QMqttClient::Mqtt5SpecificError:
            code = MqttErrorCode::ConnectionFailed;
            description = QStringLiteral("MQTT 5 专有错误");
            break;

        case QMqttClient::UnknownError:
        default:
            code = MqttErrorCode::UnknownError;
            description = QStringLiteral("Qt MQTT 客户端发生未知错误");
            break;
    }

    emit sigConnectionErrorOccurred(code, description);
}

void MqttWorker::sltClientMessageReceived(
    const QByteArray &payload,
    const QMqttTopicName &topic)
{
    emit sigMessageReceived(payload, topic.name());
}



