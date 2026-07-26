#ifndef TESTSUBSCRIBEWIDGET_H
#define TESTSUBSCRIBEWIDGET_H

#include <QObject>

/**
 * @brief 订阅面板单元测试。
 */
class TestSubscribeWidget : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 构造订阅面板测试对象。
     */
    TestSubscribeWidget();

private slots:
    /**
     * @brief 切换连接后应保留各连接自己的主题消息计数。
     */
    void testTopicCountsSurviveConnectionSwitch();
};

#endif // TESTSUBSCRIBEWIDGET_H
