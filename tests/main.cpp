#include <QtTest>
#include <QApplication>
#include <QDir>

#include "TestFilterEngine.h"
#include "TestProfileStore.h"
#include "TestMqttSessionAdapter.h"
#include "TestBackgroundLogWriter.h"
#include "TestMessageLogWidget.h"
#include "TestPublishWidget.h"
#include "TestSubscribeWidget.h"

/**
 * @brief 测试入口。
 */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setOrganizationName(QStringLiteral("AjMqtt"));
    app.setApplicationName(QStringLiteral("AjMqttTests"));

    const QString logDir = qEnvironmentVariable("AJMQTT_TEST_LOG_DIR");
    auto runTest = [&](QObject *testObject, const QString &name) {
        if (logDir.isEmpty())
        {
            return QTest::qExec(testObject, argc, argv);
        }

        QDir().mkpath(logDir);
        const QString outputPath = QDir(logDir).filePath(name + QStringLiteral(".txt"));
        const QStringList args{
            QString::fromLocal8Bit(argv[0]),
            QStringLiteral("-o"),
            outputPath + QStringLiteral(",txt")
        };
        return QTest::qExec(testObject, args);
    };

    int result = 0;

    TestFilterEngine filterTest;
    result |= runTest(&filterTest, QStringLiteral("TestFilterEngine"));

    TestProfileStore profileTest;
    result |= runTest(&profileTest, QStringLiteral("TestProfileStore"));

    TestMqttSessionAdapter adapterTest;
    result |= runTest(&adapterTest, QStringLiteral("TestMqttSessionAdapter"));

    TestBackgroundLogWriter backgroundLogWriterTest;
    result |= runTest(&backgroundLogWriterTest, QStringLiteral("TestBackgroundLogWriter"));

    TestMessageLogWidget messageLogTest;
    result |= runTest(&messageLogTest, QStringLiteral("TestMessageLogWidget"));

    TestPublishWidget publishTest;
    result |= runTest(&publishTest, QStringLiteral("TestPublishWidget"));

    TestSubscribeWidget subscribeTest;
    result |= runTest(&subscribeTest, QStringLiteral("TestSubscribeWidget"));

    return result;
}
