#include "logging/MessageFilterEngine.h"

#include <QRegularExpression>
#include "QMqttTopicFilter"
#include "QMqttTopicName"

QList<MessageRecord> MessageFilterEngine::filter(
    const QList<MessageRecord> &records,
    const FilterRule &rule
) const
{
    // 空规则直接返回全部消息。
    if (rule.isEmpty())
    {
        return records;
    }

    QList<MessageRecord> result;
    for (const auto &record : records)
    {
        if (matches(record, rule))
        {
            result.append(record);
        }
    }

    return result;
}

bool MessageFilterEngine::matches(
    const MessageRecord &record,
    const FilterRule &rule
) const
{
    const bool topicOk = rule.m_topicFilter.isEmpty()
                         || topicMatches(record.m_topic, rule.m_topicFilter);

    const QString payloadUtf8 = QString::fromUtf8(record.m_payload);
    const QString payloadLocal = QString::fromLocal8Bit(record.m_payload);
    const bool keywordOk = rule.m_keyword.isEmpty()
                           || record.m_displayText.contains(rule.m_keyword, Qt::CaseInsensitive)
                           || payloadUtf8.contains(rule.m_keyword, Qt::CaseInsensitive)
                           || payloadLocal.contains(rule.m_keyword, Qt::CaseInsensitive)
                           || record.m_topic.contains(rule.m_keyword, Qt::CaseInsensitive)
                           || record.m_connectionName.contains(rule.m_keyword, Qt::CaseInsensitive);

    const bool connectionOk = rule.m_connectionName.isEmpty()
                              || record.m_connectionName == rule.m_connectionName;

    bool timeOk = true;
    if (rule.m_fromTime.isValid())
    {
        timeOk = timeOk && record.m_timestamp >= rule.m_fromTime;
    }
    if (rule.m_toTime.isValid())
    {
        timeOk = timeOk && record.m_timestamp <= rule.m_toTime;
    }

    if (rule.m_logicOp == FilterRule::LogicOp::And)
    {
        return topicOk && keywordOk && connectionOk && timeOk;
    }

    // OR：至少有一个非空条件满足。
    bool result = false;
    if (!rule.m_topicFilter.isEmpty()) result = result || topicOk;
    if (!rule.m_keyword.isEmpty()) result = result || keywordOk;
    if (!rule.m_connectionName.isEmpty()) result = result || connectionOk;
    if (rule.m_fromTime.isValid() || rule.m_toTime.isValid()) result = result || timeOk;
    return result;
}

bool MessageFilterEngine::topicMatches(
    const QString &topic,
    const QString &filter
) const
{
    // 空过滤字符串匹配所有主题。
    if (filter.isEmpty())
    {
        return true;
    }

    if (topic == filter)
    {
        return true;
    }

    return QMqttTopicFilter(filter).match(QMqttTopicName(topic));
}

QString MessageFilterEngine::topicFilterToRegex(const QString &filter) const
{
    QString result;

    // MQTT 通配符规则：+ 匹配单层主题，# 匹配多层主题。
    for (int i = 0; i < filter.size(); ++i)
    {
        QChar c = filter[i];
        if (c == '+')
        {
            result += QStringLiteral("[^/]+");
        }
        else if (c == '#')
        {
            result += QStringLiteral(".*");
        }
        else
        {
            result += QRegularExpression::escape(QString(c));
        }
    }

    return result;
}
