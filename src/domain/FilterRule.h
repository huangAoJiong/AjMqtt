#ifndef FILTERRULE_H
#define FILTERRULE_H

#include <QString>
#include <QDateTime>

/**
 * @brief 消息过滤规则。
 *
 * 支持按主题、关键字、连接名称、时间范围组合过滤。
 */
class FilterRule
{
public:
    /**
     * @brief 多条件组合逻辑。
     */
    enum class LogicOp
    {
        And,
        Or
    };

public:
    /**
     * @brief 主题过滤，支持 MQTT 通配符 +/#。
     */
    QString m_topicFilter;

    /**
     * @brief 关键字过滤，匹配消息显示文本。
     */
    QString m_keyword;

    /**
     * @brief 按连接名称过滤。
     */
    QString m_connectionName;

    /**
     * @brief 时间范围起始，无效时间表示不限制。
     */
    QDateTime m_fromTime;

    /**
     * @brief 时间范围结束，无效时间表示不限制。
     */
    QDateTime m_toTime;

    /**
     * @brief 多条件组合方式。
     */
    LogicOp m_logicOp = LogicOp::And;

public:
    /**
     * @brief 判断过滤规则是否为空。
     */
    bool isEmpty() const
    {
        return m_topicFilter.isEmpty()
            && m_keyword.isEmpty()
            && m_connectionName.isEmpty()
            && !m_fromTime.isValid()
            && !m_toTime.isValid();
    }

    /**
     * @brief 清除所有过滤条件。
     */
    void clear()
    {
        m_topicFilter.clear();
        m_keyword.clear();
        m_connectionName.clear();
        m_fromTime = QDateTime();
        m_toTime = QDateTime();
        m_logicOp = LogicOp::And;
    }
};

#endif // FILTERRULE_H
