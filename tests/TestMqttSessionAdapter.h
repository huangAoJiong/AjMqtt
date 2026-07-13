#ifndef TESTMQTTSESSIONADAPTER_H
#define TESTMQTTSESSIONADAPTER_H

#include <QObject>

/**
 * @brief MQTT 会话适配器单元测试。
 *
 * 覆盖适配器状态管理、参数校验和错误码映射等逻辑。真实 Broker 联调
 * 由集成测试或手工测试负责。
 */
class TestMqttSessionAdapter : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 构造适配器测试对象。
     */
    TestMqttSessionAdapter();

private slots:
    void initTestCase();

    /**
     * @brief 初始状态应为 Disconnected。
     */
    void testInitialState();

    /**
     * @brief 无效连接配置应返回参数错误。
     */
    void testInvalidConnectProfile();

    /**
     * @brief 未连接时发布应返回未连接错误。
     */
    void testPublishWithoutConnection();

    /**
     * @brief 非法订阅主题应返回主题错误。
     */
    void testInvalidSubscribeTopic();

    /**
     * @brief 非法发布主题应返回主题错误。
     */
    void testInvalidPublishTopic();

    /**
     * @brief 错误码字符串映射应保持稳定。
     */
    void testErrorStringMapping();
};

#endif // TESTMQTTSESSIONADAPTER_H
