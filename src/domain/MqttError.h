#ifndef MQTTERROR_H
#define MQTTERROR_H

#include <QString>
#include <QMetaType>

/**
 * @brief MQTT 操作错误类型。
 */
enum class MqttErrorCode
{
    Success,
    NotConnected,
    AlreadyConnected,
    ConnectionFailed,
    ConnectionTimeout,
    AuthenticationFailed,
    InvalidParameter,
    SubscribeFailed,
    UnsubscribeFailed,
    PublishFailed,
    InvalidTopic,
    NetworkError,
    UnknownError
};

/**
 * @brief 将错误码转换为可读文本。
 *
 * @param code MQTT 错误码。
 * @return 错误码对应的中文描述。
 */
inline QString mqttErrorToString(MqttErrorCode code)
{
    switch (code)
    {
        case MqttErrorCode::Success:
            return QStringLiteral("成功");
        case MqttErrorCode::NotConnected:
            return QStringLiteral("未连接");
        case MqttErrorCode::AlreadyConnected:
            return QStringLiteral("已连接");
        case MqttErrorCode::ConnectionFailed:
            return QStringLiteral("连接失败");
        case MqttErrorCode::ConnectionTimeout:
            return QStringLiteral("连接超时");
        case MqttErrorCode::AuthenticationFailed:
            return QStringLiteral("认证失败");
        case MqttErrorCode::InvalidParameter:
            return QStringLiteral("参数不合法");
        case MqttErrorCode::SubscribeFailed:
            return QStringLiteral("订阅失败");
        case MqttErrorCode::UnsubscribeFailed:
            return QStringLiteral("取消订阅失败");
        case MqttErrorCode::PublishFailed:
            return QStringLiteral("发布失败");
        case MqttErrorCode::InvalidTopic:
            return QStringLiteral("主题不合法");
        case MqttErrorCode::NetworkError:
            return QStringLiteral("网络错误");
        case MqttErrorCode::UnknownError:
            return QStringLiteral("未知错误");
    }

    return QStringLiteral("未知错误");
}

Q_DECLARE_METATYPE(MqttErrorCode)

#endif // MQTTERROR_H
