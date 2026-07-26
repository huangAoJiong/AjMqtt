#ifndef TESTMESSAGELOGWIDGET_H
#define TESTMESSAGELOGWIDGET_H

#include <QObject>

/**
 * @brief 消息日志面板单元测试。
 *
 * 验证高频消息到达时表格通过定时批量刷新完成更新，
 * 以及共享日志存储在切换连接作用域时能正确过滤。
 */
class TestMessageLogWidget : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 构造消息日志测试对象。
     */
    TestMessageLogWidget();

private slots:
    /**
     * @brief 批量添加消息后应在定时刷新中更新表格。
     */
    void testBatchedAppendUpdatesTable();

    /**
     * @brief 设置连接作用域后应只显示对应连接的消息。
     */
    void testConnectionScopeFiltersSharedStore();

    void testPayloadDisplayFormatComboUpdatesDetail();
};

#endif // TESTMESSAGELOGWIDGET_H
