#include "logging/BackgroundLogWriter.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMetaObject>
#include <QPointer>
#include <QTextStream>
#include <QThread>

class BackgroundLogWriter::Worker : public QObject
{
public:
    explicit Worker(BackgroundLogWriter *owner)
        : QObject(nullptr)
        , m_owner(owner)
    {
        m_logFilePath = defaultLogFilePath();
    }

    void setLogFilePath(const QString &filePath)
    {
        const QString trimmed = filePath.trimmed();
        if (trimmed.isEmpty() || trimmed == m_logFilePath)
        {
            return;
        }

        closeFile();
        m_logFilePath = trimmed;
    }

    void setMaxFileSize(qint64 bytes)
    {
        m_maxFileSize = qMax<qint64>(1024, bytes);
    }

    void setMaxBackupFiles(int count)
    {
        m_maxBackupFiles = qMax(0, count);
    }

    void logText(const QString &message)
    {
        writeLine(formatTextLine(QDateTime::currentDateTime(), message));
    }

    void logMessage(const QDateTime &time, const QString &topic, const QByteArray &payload)
    {
        writeLine(formatPayloadLine(time.isValid() ? time : QDateTime::currentDateTime(), topic, payload));
    }

    void logMessage(const QString &topic, const QByteArray &payload)
    {
        logMessage(QDateTime::currentDateTime(), topic, payload);
    }

    void flush()
    {
        if (m_file.isOpen())
        {
            m_file.flush();
        }
    }

    void close()
    {
        closeFile();
    }

private:
    void reportWriteFailed(const QString &error)
    {
        const QPointer<BackgroundLogWriter> owner = m_owner;
        QMetaObject::invokeMethod(
            m_owner,
            [owner, error]() {
                if (owner)
                {
                    emit owner->sigWriteFailed(error);
                }
            },
            Qt::QueuedConnection
        );
    }

    static QString defaultLogFilePath()
    {
        return QDir(QDir::current().filePath(QStringLiteral("logs")))
            .filePath(QStringLiteral("AjMqtt.log"));
    }

    static QString escaped(QString text)
    {
        text.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
        text.replace(QLatin1Char('\r'), QStringLiteral("\\r"));
        text.replace(QLatin1Char('\n'), QStringLiteral("\\n"));
        text.replace(QLatin1Char('\t'), QStringLiteral("\\t"));
        return text;
    }

    static QString formatTextLine(const QDateTime &time, const QString &message)
    {
        return QStringLiteral("%1 | %2")
            .arg(time.toString(Qt::ISODateWithMs), escaped(message));
    }

    static QString formatPayloadLine(const QDateTime &time, const QString &topic, const QByteArray &payload)
    {
        QString text = QString::fromUtf8(payload);
        if (text.isEmpty() && !payload.isEmpty())
        {
            text = QStringLiteral("0x") + QString::fromLatin1(payload.toHex(' '));
        }

        return QStringLiteral("%1 | topic=%2 | payload=%3")
            .arg(time.toString(Qt::ISODateWithMs), escaped(topic), escaped(text));
    }

    bool ensureFileOpen()
    {
        if (m_file.isOpen())
        {
            return true;
        }

        const QFileInfo info(m_logFilePath);
        if (!QDir().mkpath(info.absolutePath()))
        {
            reportWriteFailed(QStringLiteral("Cannot create log directory: %1").arg(info.absolutePath()));
            return false;
        }

        m_file.setFileName(m_logFilePath);
        if (!m_file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        {
            reportWriteFailed(QStringLiteral("Cannot open log file: %1").arg(m_file.errorString()));
            return false;
        }

        return true;
    }

    void writeLine(const QString &line)
    {
        const QByteArray bytes = line.toUtf8() + '\n';
        rotateIfNeeded(bytes.size());

        if (!ensureFileOpen())
        {
            return;
        }

        if (m_file.write(bytes) < 0)
        {
            reportWriteFailed(QStringLiteral("Cannot write log file: %1").arg(m_file.errorString()));
            return;
        }

        m_file.flush();
    }

    void rotateIfNeeded(qint64 nextWriteSize)
    {
        if (m_maxFileSize <= 0)
        {
            return;
        }

        const qint64 currentSize = m_file.isOpen()
            ? m_file.size()
            : QFileInfo(m_logFilePath).size();
        if (currentSize <= 0 || currentSize + nextWriteSize <= m_maxFileSize)
        {
            return;
        }

        closeFile();
        rotateFiles();
    }

    void rotateFiles()
    {
        if (m_maxBackupFiles <= 0)
        {
            QFile::remove(m_logFilePath);
            return;
        }

        QFile::remove(QStringLiteral("%1.%2").arg(m_logFilePath).arg(m_maxBackupFiles));
        for (int index = m_maxBackupFiles - 1; index >= 1; --index)
        {
            const QString from = QStringLiteral("%1.%2").arg(m_logFilePath).arg(index);
            const QString to = QStringLiteral("%1.%2").arg(m_logFilePath).arg(index + 1);
            if (QFileInfo::exists(from))
            {
                QFile::rename(from, to);
            }
        }

        if (QFileInfo::exists(m_logFilePath) && !QFile::rename(m_logFilePath, m_logFilePath + QStringLiteral(".1")))
        {
            reportWriteFailed(QStringLiteral("Cannot rotate log file: %1").arg(m_logFilePath));
        }
    }

    void closeFile()
    {
        if (m_file.isOpen())
        {
            m_file.flush();
            m_file.close();
        }
    }

private:
    QPointer<BackgroundLogWriter> m_owner;
    QString m_logFilePath;
    QFile m_file;
    qint64 m_maxFileSize = BackgroundLogWriter::kDefaultMaxFileSize;
    int m_maxBackupFiles = BackgroundLogWriter::kDefaultMaxBackupFiles;
};

BackgroundLogWriter *BackgroundLogWriter::instance()
{
    static BackgroundLogWriter writer;
    return &writer;
}

BackgroundLogWriter::BackgroundLogWriter(QObject *parent)
    : QObject(parent)
    , m_thread(new QThread(this))
    , m_worker(new Worker(this))
{
    m_thread->setObjectName(QStringLiteral("BackgroundLogWriterThread"));
    m_worker->moveToThread(m_thread);

    connect(m_thread, &QThread::finished, m_worker, &QObject::deleteLater);

    m_thread->start();
}

BackgroundLogWriter::~BackgroundLogWriter()
{
    if (m_thread && m_thread->isRunning())
    {
        QMetaObject::invokeMethod(m_worker, [this]() { m_worker->close(); }, Qt::BlockingQueuedConnection);
        m_thread->quit();
        m_thread->wait();
    }
}

void BackgroundLogWriter::setLogFilePath(const QString &filePath)
{
    QMetaObject::invokeMethod(m_worker, [this, filePath]() { m_worker->setLogFilePath(filePath); }, Qt::QueuedConnection);
}

void BackgroundLogWriter::setMaxFileSize(qint64 bytes)
{
    QMetaObject::invokeMethod(m_worker, [this, bytes]() { m_worker->setMaxFileSize(bytes); }, Qt::QueuedConnection);
}

void BackgroundLogWriter::setMaxBackupFiles(int count)
{
    QMetaObject::invokeMethod(m_worker, [this, count]() { m_worker->setMaxBackupFiles(count); }, Qt::QueuedConnection);
}

void BackgroundLogWriter::logText(const QString &message)
{
    QMetaObject::invokeMethod(m_worker, [this, message]() { m_worker->logText(message); }, Qt::QueuedConnection);
}

void BackgroundLogWriter::logMessage(const QDateTime &time, const QString &topic, const QByteArray &payload)
{
    QMetaObject::invokeMethod(
        m_worker,
        [this, time, topic, payload]() { m_worker->logMessage(time, topic, payload); },
        Qt::QueuedConnection
    );
}

void BackgroundLogWriter::logMessage(const QString &topic, const QByteArray &payload)
{
    QMetaObject::invokeMethod(
        m_worker,
        [this, topic, payload]() { m_worker->logMessage(topic, payload); },
        Qt::QueuedConnection
    );
}

void BackgroundLogWriter::flush()
{
    QMetaObject::invokeMethod(m_worker, [this]() { m_worker->flush(); }, Qt::BlockingQueuedConnection);
}
