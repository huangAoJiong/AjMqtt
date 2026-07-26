#ifndef TESTPUBLISHWIDGET_H
#define TESTPUBLISHWIDGET_H

#include <QObject>

/**
 * @brief 发布面板单元测试。
 *
 * 重点验证定时发布、连接切换时工作区隔离，以及已保存发布配置功能。
 */
class TestPublishWidget : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 构造发布面板测试对象。
     */
    TestPublishWidget();

private slots:
    /**
     * @brief 定时发布应按间隔触发发布信号。
     */
    void testTimedPublishEmitsSignals();

    /**
     * @brief 定时发布期间应锁定开始时的发送目标。
     */
    void testTimedPublishLocksTargets();

    /**
     * @brief 切换连接后不应停止其他连接正在进行的定时发布。
     */
    void testTimedPublishContinuesAfterConnectionSwitch();

    void testMultipleConnectionsKeepIndependentTimedPublish();

    /**
     * @brief 点击保存按钮应新增已保存发布配置。
     */
    void testSaveTopicButtonAddsTemplate();
};

#endif // TESTPUBLISHWIDGET_H
