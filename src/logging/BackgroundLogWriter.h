#ifndef BACKGROUNDLOGWRITER_H
#define BACKGROUNDLOGWRITER_H

#include <QObject>
#include <QByteArray>
#include <QDateTime>
#include <QString>

class QThread;

class BackgroundLogWriter : public QObject
{
    Q_OBJECT

public:
    static constexpr qint64 kDefaultMaxFileSize = 10 * 1024 * 1024;
    static constexpr int kDefaultMaxBackupFiles = 5;

    static BackgroundLogWriter *instance();

    void setLogFilePath(const QString &filePath);
    void setMaxFileSize(qint64 bytes);
    void setMaxBackupFiles(int count);

public slots:
    void logText(const QString &message);
    void logMessage(const QDateTime &time, const QString &topic, const QByteArray &payload);
    void logMessage(const QString &topic, const QByteArray &payload);
    void flush();

signals:
    void sigWriteFailed(const QString &error);

private:
    explicit BackgroundLogWriter(QObject *parent = nullptr);
    ~BackgroundLogWriter() override;

    Q_DISABLE_COPY(BackgroundLogWriter)

private:
    class Worker;

    QThread *m_thread = nullptr;
    Worker *m_worker = nullptr;
};

#endif // BACKGROUNDLOGWRITER_H
