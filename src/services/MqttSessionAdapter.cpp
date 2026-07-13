#include "services/MqttSessionAdapter.h"
#include "services/MqttWorker.h"

#include <QThread>
#include <QMqttTopicFilter>
#include <QMqttTopicName>

#include <algorithm>

MqttSessionAdapter::MqttSessionAdapter(QObject *parent)
    : IMqttSessionAdapter(parent)
{
    qRegisterMetaType<ConnectionProfile>("ConnectionProfile");

    m_workerThread = new QThread(this);
    m_workerThread->setObjectName(QStringLiteral("MqttWorkerThread"));

    m_worker = new MqttWorker();
    m_worker->moveToThread(m_workerThread);
    QObject::connect(m_workerThread, &QThread::finished,
                     m_worker, &QObject::deleteLater);

    QObject::connect(m_worker, &MqttWorker::sigConnected,
                     this, &MqttSessionAdapter::sltWorkerConnected);
    QObject::connect(m_worker, &MqttWorker::sigDisconnected,
                     this, &MqttSessionAdapter::sltWorkerDisconnected);
    QObject::connect(m_worker, &MqttWorker::sigConnectionErrorOccurred,
                     this, &MqttSessionAdapter::sltWorkerError);
    QObject::connect(m_worker, &MqttWorker::sigMessageReceived,
                     this, &MqttSessionAdapter::sltWorkerMessageReceived);

    m_workerThread->start();
}

MqttSessionAdapter::~MqttSessionAdapter()
{
    if (m_workerThread->isRunning())
    {
        // 闃诲绛夊緟宸ヤ綔绾跨▼瀹屾垚娓呯悊
        QMetaObject::invokeMethod(m_worker, "sltCancel", Qt::BlockingQueuedConnection);
        m_workerThread->quit();
        m_workerThread->wait();
    }
    m_worker = nullptr;
}

IMqttSessionAdapter::State MqttSessionAdapter::state() const
{
    return m_state;
}

ConnectionProfile MqttSessionAdapter::profile() const
{
    return m_profile;
}

QStringList MqttSessionAdapter::subscriptions() const
{
    QStringList result;
    for (const auto &subscription : m_subscriptions) result.append(subscription.topic);
    return result;
}

void MqttSessionAdapter::sltConnect(const ConnectionProfile &profile)
{
    if (m_state != State::Disconnected)
    {
        emit sigErrorOccurred(
            MqttErrorCode::AlreadyConnected,
            QStringLiteral("褰撳墠宸茶繛鎺ワ紝璇峰厛鏂紑")
        );
        return;
    }

    if (!profile.isValid())
    {
        emit sigErrorOccurred(
            MqttErrorCode::InvalidParameter,
            QStringLiteral("连接配置不完整，无法创建 MQTT 客户端")
        );
        return;
    }

    m_profile = profile;

    // 从配置加载默认订阅。
    m_subscriptions.clear();

    for (const QString &topic : m_profile.m_defaultSubscriptions)
    {
        if (topic.isEmpty())
        {
            continue;
        }

        bool exists = false;
        for (const auto &subscription : m_subscriptions)
        {
            if (subscription.topic == topic)
            {
                exists = true;
                break;
            }
        }

        if (!exists)
        {
            SubscriptionInfo subscriptionInfo;
            subscriptionInfo.topic = topic;
            subscriptionInfo.qos = m_profile.m_defaultQoS;
            m_subscriptions.append(subscriptionInfo);
        }
    }

    setState(State::Connecting);

    // 将连接操作交给工作线程。
    QMetaObject::invokeMethod(
        m_worker, "sltConnect", Qt::QueuedConnection,
        Q_ARG(ConnectionProfile, profile)
    );
}

void MqttSessionAdapter::sltDisconnect()
{
    if (m_state == State::Disconnected)
    {
        return;
    }

    setState(State::Disconnecting);

    QMetaObject::invokeMethod(
        m_worker, "sltDisconnect", Qt::QueuedConnection
    );
}

void MqttSessionAdapter::sltSubscribe(const QString &topic, int qos)
{
    const QMqttTopicFilter filter(topic);
    if (!filter.isValid())
    {
        emit sigErrorOccurred(
            MqttErrorCode::InvalidTopic,
            QStringLiteral("璁㈤槄涓婚涓嶅悎娉曪紝topic=%1").arg(topic)
        );
        return;
    }

    for (auto &subscription : m_subscriptions)
    {
        if (subscription.topic == topic)
        {
            if (subscription.qos != qos)
            {
                subscription.qos = qos;
                if (m_state == State::Connected)
                    QMetaObject::invokeMethod(m_worker, "sltSubscribe", Qt::QueuedConnection,
                                              Q_ARG(QString, topic), Q_ARG(int, qos));
            }
            return;
        }
    }

    SubscriptionInfo subscriptionInfo;
    subscriptionInfo.topic = topic;
    subscriptionInfo.qos = qos;
    m_subscriptions.append(subscriptionInfo);

    if (m_state == State::Connected)
    {
        QMetaObject::invokeMethod(
            m_worker, "sltSubscribe", Qt::QueuedConnection,
            Q_ARG(QString, topic), Q_ARG(int, qos)
        );
    }
}

void MqttSessionAdapter::sltUnsubscribe(const QString &topic)
{
    const QMqttTopicFilter filter(topic);
    if (!filter.isValid())
    {
        emit sigErrorOccurred(
            MqttErrorCode::InvalidTopic,
            QStringLiteral("鍙栨秷璁㈤槄涓婚涓嶅悎娉曪紝topic=%1").arg(topic)
        );
        return;
    }

    int removedCount = 0;
    m_subscriptions.erase(
        std::remove_if(
            m_subscriptions.begin(),
            m_subscriptions.end(),
            [&](const SubscriptionInfo &subscription)
            {
                if (subscription.topic == topic)
                {
                    ++removedCount;
                    return true;
                }
                return false;
            }
        ),
        m_subscriptions.end()
    );

    if (removedCount == 0)
    {
        return;
    }

    if (m_state == State::Connected)
    {
        QMetaObject::invokeMethod(
            m_worker, "sltUnsubscribe", Qt::QueuedConnection,
            Q_ARG(QString, topic)
        );
    }
}

void MqttSessionAdapter::sltPublish(
    const QString &topic,
    const QByteArray &payload,
    int qos,
    bool retain
)
{
    const QMqttTopicName topicName(topic);
    if (!topicName.isValid())
    {
        emit sigErrorOccurred(
            MqttErrorCode::InvalidTopic,
            QStringLiteral("鍙戝竷涓婚涓嶅悎娉曪紝topic=%1").arg(topic)
        );
        return;
    }

    if (m_state != State::Connected)
    {
        emit sigErrorOccurred(
            MqttErrorCode::NotConnected,
            QStringLiteral("未连接到 Broker，无法发布")
        );
        return;
    }

    QMetaObject::invokeMethod(
        m_worker, "sltPublish", Qt::QueuedConnection,
        Q_ARG(QString, topic),
        Q_ARG(QByteArray, payload),
        Q_ARG(int, qos),
        Q_ARG(bool, retain)
    );
}

// 状态管理。

void MqttSessionAdapter::setState(State newState)
{
    if (m_state != newState)
    {
        m_state = newState;
        emit sigStateChanged(m_state);
    }
}

// 工作线程信号回调，均在主线程执行。

void MqttSessionAdapter::sltWorkerConnected()
{
    setState(State::Connected);

    // 连接建立后将本地缓存的订阅重新提交给工作线程。
    for (const auto &subscription : m_subscriptions)
    {
        QMetaObject::invokeMethod(
            m_worker, "sltSubscribe", Qt::QueuedConnection,
            Q_ARG(QString, subscription.topic),
            Q_ARG(int, subscription.qos)
        );
    }
}

void MqttSessionAdapter::sltWorkerDisconnected()
{
    setState(State::Disconnected);
}

void MqttSessionAdapter::sltWorkerError(MqttErrorCode code, const QString &description)
{
    setState(State::Disconnected);
    emit sigErrorOccurred(code, description);
}

void MqttSessionAdapter::sltWorkerMessageReceived(
    const QByteArray &payload,
    const QString &topic
)
{
    MessageRecord record(
        m_profile.m_name,
        topic,
        MessageRecord::Direction::Received,
        payload
    );
    emit sigMessageReceived(record);
}



