#include "TestProfileStore.h"

#include <QtTest/QtTest>
#include <QSettings>

#include "config/ConnectionProfileStore.h"
#include "config/ConfigConstants.h"

// 测试使用独立组织名和应用名，避免污染正式配置。
static const QString kTestOrg  = QStringLiteral("AjMqttTests");
static const QString kTestApp  = QStringLiteral("ProfileStoreTest");

void TestProfileStore::initTestCase()
{
    // 清理可能遗留的测试数据。
    QSettings settings(kTestOrg, kTestApp);
    settings.clear();
}

void TestProfileStore::cleanupTestCase()
{
    QSettings settings(kTestOrg, kTestApp);
    settings.clear();
}

void TestProfileStore::testSaveAndLoad()
{
    ConnectionProfileStore store;

    ConnectionProfile p;
    p.m_name = QStringLiteral("test-broker");
    p.m_host = QStringLiteral("test-broker.local");
    p.m_port = 1883;
    p.m_userName = QStringLiteral("user1");
    p.m_defaultQoS = 1;
    p.m_defaultSubscriptions = QStringList{"home/#", "office/+"};
    p.m_autoConnect = true;
    p.m_keepAlive = 120;

    bool ok = store.saveProfile(p);
    QVERIFY(ok);

    ConnectionProfile loaded = store.findByName("test-broker");
    QVERIFY(loaded.isValid());
    QCOMPARE(loaded.m_host, QString("test-broker.local"));
    QCOMPARE(loaded.m_port, 1883);
    QCOMPARE(loaded.m_userName, QString("user1"));
    QCOMPARE(loaded.m_defaultQoS, 1);
    QCOMPARE(loaded.m_autoConnect, true);
    QCOMPARE(loaded.m_keepAlive, 120);
    QCOMPARE(loaded.m_defaultSubscriptions.size(), 2);
    QCOMPARE(loaded.m_defaultSubscriptions[0], QString("home/#"));
}

void TestProfileStore::testDeleteProfile()
{
    ConnectionProfileStore store;

    ConnectionProfile p;
    p.m_name = QStringLiteral("to-delete");
    p.m_host = QStringLiteral("broker.local");
    store.saveProfile(p);

    QVERIFY(store.contains("to-delete"));

    bool ok = store.deleteProfile("to-delete");
    QVERIFY(ok);

    QVERIFY(!store.contains("to-delete"));
    QVERIFY(!store.findByName("to-delete").isValid());
}

void TestProfileStore::testRecentConnections()
{
    ConnectionProfileStore store;

    store.addRecentConnection("alpha");
    store.addRecentConnection("beta");
    store.addRecentConnection("gamma");

    QStringList recent = store.recentConnections();
    QVERIFY(recent.size() >= 3);
    QCOMPARE(recent[0], QString("gamma"));
    QCOMPARE(recent[1], QString("beta"));

    // 重复添加应移动到最前。
    store.addRecentConnection("alpha");
    recent = store.recentConnections();
    QCOMPARE(recent[0], QString("alpha"));

    // 鍒犻櫎
    store.removeRecentConnection("beta");
    recent = store.recentConnections();
    QVERIFY(!recent.contains("beta"));

    // 娓呯┖
    store.clearRecentConnections();
    recent = store.recentConnections();
    QCOMPARE(recent.size(), 0);
}

void TestProfileStore::testFindNonExistent()
{
    ConnectionProfileStore store;
    ConnectionProfile p = store.findByName("non-existent");
    QVERIFY(!p.isValid());
    QVERIFY(!store.contains("non-existent"));
}

void TestProfileStore::testSaveEmptyNameFails()
{
    ConnectionProfileStore store;

    ConnectionProfile p;
    p.m_name = QString();
    p.m_host = QStringLiteral("broker.local");

    bool ok = store.saveProfile(p);
    QVERIFY(!ok);

    p.m_name = QStringLiteral("valid");
    p.m_host = QString();
    ok = store.saveProfile(p);
    QVERIFY(!ok);
}



