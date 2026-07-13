#ifndef TESTFILTERENGINE_H
#define TESTFILTERENGINE_H

#include <QObject>

/**
 * @brief 消息过滤引擎单元测试。
 */
class TestFilterEngine : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    /**
     * @brief 空规则应返回全部消息。
     */
    void testEmptyRule();

    /**
     * @brief 验证主题过滤。
     */
    void testTopicFilter();

    /**
     * @brief 验证关键字过滤。
     */
    void testKeywordFilter();

    /**
     * @brief 验证连接名称过滤。
     */
    void testConnectionFilter();

    /**
     * @brief 验证时间范围过滤。
     */
    void testTimeRangeFilter();

    /**
     * @brief 验证 AND 组合过滤。
     */
    void testAndCombination();

    /**
     * @brief 验证 OR 组合过滤。
     */
    void testOrCombination();

    /**
     * @brief 无匹配结果时应返回空列表。
     */
    void testNoMatchReturnsEmpty();

    /**
     * @brief 验证 MQTT 单层通配符 +。
     */
    void testTopicWildcardSingle();

    /**
     * @brief 验证 MQTT 多层通配符 #。
     */
    void testTopicWildcardMulti();

    /**
     * @brief 验证大数据量过滤性能。
     */
    void testLargeDataSet();

    /**
     * @brief 验证过滤控件取消勾选后不会继续保留对应过滤条件。
     */
    void testDisabledControlsDoNotFilter();
};

#endif // TESTFILTERENGINE_H
