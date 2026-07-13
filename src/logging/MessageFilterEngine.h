#ifndef MESSAGEFILTERENGINE_H
#define MESSAGEFILTERENGINE_H

#include <QList>

#include "domain/MessageRecord.h"
#include "domain/FilterRule.h"

/**
 * @brief 消息过滤引擎。
 *
 * 根据 FilterRule 对 MessageRecord 列表进行结构化过滤。
 */
class MessageFilterEngine
{
public:
    MessageFilterEngine() = default;

    /**
     * @brief 应用过滤规则。
     *
     * @param records 待过滤的消息列表。
     * @param rule 过滤规则。
     * @return 符合条件的消息子集。
     */
    QList<MessageRecord> filter(
        const QList<MessageRecord> &records,
        const FilterRule &rule
    ) const;

private:
    // 判断单条消息是否匹配规则。
    bool matches(const MessageRecord &record, const FilterRule &rule) const;

    // 主题匹配，支持 MQTT 通配符 +/#。
    bool topicMatches(const QString &topic, const QString &filter) const;

    // 将 MQTT 主题过滤表达式转换为正则表达式。
    QString topicFilterToRegex(const QString &filter) const;
};

#endif // MESSAGEFILTERENGINE_H
