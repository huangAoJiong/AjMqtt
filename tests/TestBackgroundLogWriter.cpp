#include "TestBackgroundLogWriter.h"

#include <QtTest>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "logging/BackgroundLogWriter.h"

void TestBackgroundLogWriter::writesTextAndRotatesFiles()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString logPath = QDir(dir.path()).filePath(QStringLiteral("mqtt.log"));
    auto *writer = BackgroundLogWriter::instance();
    writer->setLogFilePath(logPath);
    writer->setMaxFileSize(120);
    writer->setMaxBackupFiles(2);

    for (int i = 0; i < 80; ++i)
    {
        writer->logText(QStringLiteral("plain message %1 with enough bytes to rotate repeatedly").arg(i));
        writer->logMessage(
            QDateTime::fromString(QStringLiteral("2026-07-27T12:00:00.000"), Qt::ISODateWithMs),
            QStringLiteral("factory/device/%1").arg(i),
            QByteArray("payload")
        );
    }
    writer->flush();

    QVERIFY2(QFileInfo::exists(logPath), qPrintable(logPath));
    QVERIFY2(QFileInfo::exists(logPath + QStringLiteral(".1")), qPrintable(logPath + QStringLiteral(".1")));
    QVERIFY2(QFileInfo::exists(logPath + QStringLiteral(".2")), qPrintable(logPath + QStringLiteral(".2")));
    QVERIFY(QFileInfo(logPath).size() > 0);
    QVERIFY(QFileInfo(logPath + QStringLiteral(".1")).size() > 0);
    QVERIFY(QFileInfo(logPath + QStringLiteral(".2")).size() > 0);

    QFile current(logPath);
    QVERIFY(current.open(QIODevice::ReadOnly | QIODevice::Text));
    const QByteArray content = current.readAll();
    QVERIFY(content.contains("topic=factory/device/7") || content.contains("plain message 7"));

    writer->setMaxFileSize(BackgroundLogWriter::kDefaultMaxFileSize);
    writer->setMaxBackupFiles(BackgroundLogWriter::kDefaultMaxBackupFiles);
    writer->flush();
}
