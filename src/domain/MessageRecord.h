#ifndef MESSAGERECORD_H
#define MESSAGERECORD_H

#include <QString>
#include <QByteArray>
#include <QDateTime>
#include <QMetaType>

/**
 * @brief MQTT 消息记录模型。
 *
 * 表示一条完整的 MQTT 消息记录，包含连接名称、主题、方向、负载、
 * QoS、保留标记和时间戳等字段。
 */
class MessageRecord
{
public:
    /**
     * @brief 消息方向。
     */
    enum class Direction
    {
        Received,
        Sent
    };

public:
    /**
     * @brief 消息所属连接名称。
     */
    QString m_connectionName;

    /**
     * @brief MQTT 消息主题。
     */
    QString m_topic;

    /**
     * @brief 消息方向。
     */
    Direction m_direction = Direction::Received;

    /**
     * @brief 消息到达或发送的时间戳。
     */
    QDateTime m_timestamp;

    /**
     * @brief 消息 QoS 等级，取值范围为 0/1/2。
     */
    int m_qos = 0;

    /**
     * @brief MQTT 保留消息标记。
     */
    bool m_retain = false;

    /**
     * @brief 原始消息负载。
     */
    QByteArray m_payload;

    /**
     * @brief 用于表格和过滤显示的文本。
     */
    QString m_displayText;

public:
    /**
     * @brief 构造空消息记录。
     */
    MessageRecord() = default;

    /**
     * @brief 构造一条完整消息记录。
     *
     * @param connectionName 连接名称。
     * @param topic MQTT 消息主题。
     * @param direction 消息方向。
     * @param payload 原始负载。
     * @param qos QoS 等级。
     * @param retain 保留消息标记。
     */
    MessageRecord(
        const QString &connectionName,
        const QString &topic,
        Direction direction,
        const QByteArray &payload,
        int qos = 0,
        bool retain = false
    );

    /**
     * @brief 根据负载生成显示文本。
     *
     * @param payload 原始负载。
     * @return UTF-8 文本或十六进制显示文本。
     */
    static QString makeDisplayText(const QByteArray &payload);

    /**
     * @brief 将消息方向转换为显示字符串。
     *
     * @param d 消息方向。
     * @return 方向对应的中文文本。
     */
    static QString directionToString(Direction d);
};

Q_DECLARE_METATYPE(MessageRecord)

#endif // MESSAGERECORD_H
