#include "TestMqttSessionAdapter.h"

#include <QMetaType>
#include <QtTest/QtTest>
#include <QSignalSpy>

#include "domain/IMqttSessionAdapter.h"
#include "services/MqttSessionAdapter.h"
#include "domain/MqttError.h"

TestMqttSessionAdapter::TestMqttSessionAdapter()
{
}

void TestMqttSessionAdapter::initTestCase()
{
    qRegisterMetaType<MqttErrorCode>("MqttErrorCode");
    qRegisterMetaType<MessageRecord>("MessageRecord");
}

void TestMqttSessionAdapter::testInitialState()
{
    MqttSessionAdapter adapter;

    QCOMPARE(adapter.state(), IMqttSessionAdapter::State::Disconnected);
    QCOMPARE(adapter.profile().m_name, QString());
}

void TestMqttSessionAdapter::testInvalidConnectProfile()
{
    MqttSessionAdapter adapter;
    QSignalSpy errorSpy(&adapter, &IMqttSessionAdapter::sigErrorOccurred);

    ConnectionProfile profile;
    profile.m_name = QStringLiteral("测试连接");
    profile.m_host.clear();

    adapter.sltConnect(profile);

    QCOMPARE(adapter.state(), IMqttSessionAdapter::State::Disconnected);
    QCOMPARE(errorSpy.count(), 1);

    const QList<QVariant> arguments = errorSpy.takeFirst();
    QCOMPARE(arguments.at(0).toInt(), static_cast<int>(MqttErrorCode::InvalidParameter));
}

void TestMqttSessionAdapter::testPublishWithoutConnection()
{
    MqttSessionAdapter adapter;
    QSignalSpy errorSpy(&adapter, &IMqttSessionAdapter::sigErrorOccurred);

    adapter.sltPublish(QStringLiteral("sensor/temperature"), QByteArrayLiteral("25"));

    QCOMPARE(errorSpy.count(), 1);

    const QList<QVariant> arguments = errorSpy.takeFirst();
    QCOMPARE(arguments.at(0).toInt(), static_cast<int>(MqttErrorCode::NotConnected));
}

void TestMqttSessionAdapter::testInvalidSubscribeTopic()
{
    MqttSessionAdapter adapter;
    QSignalSpy errorSpy(&adapter, &IMqttSessionAdapter::sigErrorOccurred);

    adapter.sltSubscribe(QStringLiteral("sensor/#/temperature"), 0);

    QCOMPARE(errorSpy.count(), 1);

    const QList<QVariant> arguments = errorSpy.takeFirst();
    QCOMPARE(arguments.at(0).toInt(), static_cast<int>(MqttErrorCode::InvalidTopic));
}

void TestMqttSessionAdapter::testInvalidPublishTopic()
{
    MqttSessionAdapter adapter;
    QSignalSpy errorSpy(&adapter, &IMqttSessionAdapter::sigErrorOccurred);

    adapter.sltPublish(QStringLiteral("sensor/#/temperature"), QByteArrayLiteral("25"));

    QCOMPARE(errorSpy.count(), 1);

    const QList<QVariant> arguments = errorSpy.takeFirst();
    QCOMPARE(arguments.at(0).toInt(), static_cast<int>(MqttErrorCode::InvalidTopic));
}

void TestMqttSessionAdapter::testErrorStringMapping()
{
    QCOMPARE(mqttErrorToString(MqttErrorCode::Success), QStringLiteral("成功"));
    QCOMPARE(mqttErrorToString(MqttErrorCode::NotConnected), QStringLiteral("未连接"));
    QCOMPARE(mqttErrorToString(MqttErrorCode::PublishFailed), QStringLiteral("发布失败"));
}



