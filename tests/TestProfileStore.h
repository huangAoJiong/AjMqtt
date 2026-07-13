#ifndef TESTPROFILESTORE_H
#define TESTPROFILESTORE_H

#include <QObject>

/**
 * @brief 连接配置持久化单元测试。
 */
class TestProfileStore : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();

    /**
     * @brief 验证配置保存和恢复。
     */
    void testSaveAndLoad();

    /**
     * @brief 验证配置删除。
     */
    void testDeleteProfile();

    /**
     * @brief 验证最近连接管理。
     */
    void testRecentConnections();

    /**
     * @brief 配置不存在时应返回无效配置。
     */
    void testFindNonExistent();

    /**
     * @brief 空名称或空主机保存应失败。
     */
    void testSaveEmptyNameFails();
};

#endif // TESTPROFILESTORE_H
