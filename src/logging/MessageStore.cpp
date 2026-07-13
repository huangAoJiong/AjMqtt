#include "logging/MessageStore.h"

MessageStore::MessageStore(QObject *parent)
    : QObject(parent)
{
}

void MessageStore::addRecord(const MessageRecord &record)
{
    QWriteLocker locker(&m_lock);

    m_records.append(record);

    // 瓒呰繃涓婇檺鏃朵涪寮冩渶鏃х殑
    while (m_records.size() > m_maxMessages)
    {
        m_records.removeFirst();
    }

    locker.unlock();
    emit sigRecordAdded(record);
}

QList<MessageRecord> MessageStore::allRecords() const
{
    QReadLocker locker(&m_lock);
    return m_records;
}

int MessageStore::count() const
{
    QReadLocker locker(&m_lock);
    return m_records.size();
}

void MessageStore::clear()
{
    QWriteLocker locker(&m_lock);
    m_records.clear();
    locker.unlock();
    emit sigCleared();
}

void MessageStore::setMaxMessages(int maxMessages)
{
    QWriteLocker locker(&m_lock);
    m_maxMessages = qMax(10, maxMessages);

    // 濡傛灉鐜版湁璁板綍瓒呭嚭鏂颁笂闄愶紝瑁佸壀
    while (m_records.size() > m_maxMessages)
    {
        m_records.removeFirst();
    }
}

int MessageStore::maxMessages() const
{
    QReadLocker locker(&m_lock);
    return m_maxMessages;
}



