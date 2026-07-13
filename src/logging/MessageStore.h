#ifndef MESSAGESTORE_H
#define MESSAGESTORE_H

#include <QObject>
#include <QList>
#include <QReadWriteLock>

#include "domain/MessageRecord.h"

/**
 * @brief 消息存储容器。
 *
 * 提供带容量限制的线程安全消息存储。超过最大数量时会自动丢弃最旧消息，
 * 适合高频接收场景下作为 UI 批量刷新前的共享数据源。
 */
class MessageStore : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 默认最大消息数量。
     */
    static constexpr int kDefaultMaxMessages = 10000;

    /**
     * @brief 构造消息存储容器。
     *
     * @param parent Qt 父对象。
     */
    explicit MessageStore(QObject *parent = nullptr);

    /**
     * @brief 添加一条消息记录。
     *
     * @param record 待添加的消息记录。
     */
    void addRecord(const MessageRecord &record);

    /**
     * @brief 获取当前存储的所有消息。
     *
     * @return 消息记录副本列表。
     */
    QList<MessageRecord> allRecords() const;

    /**
     * @brief 获取当前消息数量。
     *
     * @return 消息记录数量。
     */
    int count() const;

    /**
     * @brief 清空所有消息。
     */
    void clear();

    /**
     * @brief 设置最大消息数量。
     *
     * @param maxMessages 最大消息数量，小于 1 时会被修正为 1。
     */
    void setMaxMessages(int maxMessages);

    /**
     * @brief 获取当前最大消息数量。
     *
     * @return 最大消息数量。
     */
    int maxMessages() const;

signals:
    /**
     * @brief 新消息添加后发出。
     *
     * @param record 新增消息记录。
     */
    void sigRecordAdded(const MessageRecord &record);

    /**
     * @brief 消息存储被清空后发出。
     */
    void sigCleared();

private:
    // 消息记录缓存。
    QList<MessageRecord> m_records;

    // 最大缓存消息数量。
    int m_maxMessages = kDefaultMaxMessages;

    // 保护消息缓存的读写锁。
    mutable QReadWriteLock m_lock;
};

#endif // MESSAGESTORE_H
