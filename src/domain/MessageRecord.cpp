#include "domain/MessageRecord.h"

MessageRecord::MessageRecord(
    const QString &connectionName,
    const QString &topic,
    Direction direction,
    const QByteArray &payload,
    int qos,
    bool retain
)
    : m_connectionName(connectionName)
    , m_topic(topic)
    , m_direction(direction)
    , m_timestamp(QDateTime::currentDateTime())
    , m_qos(qos)
    , m_retain(retain)
    , m_payload(payload)
    , m_displayText(makeDisplayText(payload))
{
}

QString MessageRecord::makeDisplayText(const QByteArray &payload)
{
    QString text = QString::fromUtf8(payload);
    if (text.isEmpty())
    {
        // UTF-8 瑙ｇ爜澶辫触鏃朵互鍗佸叚杩涘埗鏄剧ず
        text = QString("0x" + payload.toHex(' '));
    }
    return text;
}

QString MessageRecord::directionToString(Direction d)
{
    switch (d)
    {
        case Direction::Received:
            return QStringLiteral("接收");
        case Direction::Sent:
            return QStringLiteral("发送");
    }

    return QStringLiteral("未知");
}



