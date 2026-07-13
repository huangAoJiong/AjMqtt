#ifndef CONNECTIONPROFILE_H
#define CONNECTIONPROFILE_H

#include <QString>
#include <QStringList>
#include <QHash>
#include <QVariant>
#include <QMetaType>

/**
 * @brief MQTT 连接配置模型。
 *
 * 保存单条 MQTT 连接的可持久化字段，包括 Broker 地址、认证信息、
 * 默认 QoS、默认订阅列表、客户端 ID 和自动连接标记等。
 */
class ConnectionProfile
{
public:
    /**
     * @brief 默认 MQTT Broker 端口。
     */
    static constexpr quint16 kDefaultPort = 1883;

    /**
     * @brief 默认 QoS 等级。
     */
    static constexpr int kDefaultQoS = 0;

public:
    /**
     * @brief 构造空连接配置。
     */
    ConnectionProfile() = default;

    /**
     * @brief 连接名称，作为配置唯一标识。
     */
    QString m_name;

    /**
     * @brief Broker 主机地址或 IP。
     */
    QString m_host;

    /**
     * @brief Broker 端口。
     */
    quint16 m_port = kDefaultPort;

    /**
     * @brief 用户名，可为空。
     */
    QString m_userName;

    /**
     * @brief 密码，可为空。
     */
    QString m_password;

    /**
     * @brief 默认发布和订阅 QoS，取值范围为 0/1/2。
     */
    int m_defaultQoS = kDefaultQoS;

    /**
     * @brief 初次连接时自动订阅的默认主题列表。
     */
    QStringList m_defaultSubscriptions;

    /**
     * @brief 程序启动时是否自动连接。
     */
    bool m_autoConnect = false;

    /**
     * @brief MQTT 客户端 ID，为空时由 Qt MQTT 自动生成。
     */
    QString m_clientId;

    /**
     * @brief 是否使用清理会话。
     */
    bool m_cleanSession = true;

    /**
     * @brief Keep Alive 间隔，单位为秒。
     */
    int m_keepAlive = 60;

public:
    /**
     * @brief 将配置序列化为 QVariantHash。
     *
     * @return 可写入 QSettings 的键值集合。
     */
    QVariantHash toHash() const
    {
        QVariantHash h;
        h["name"]                 = m_name;
        h["host"]                 = m_host;
        h["port"]                 = m_port;
        h["userName"]             = m_userName;
        h["password"]             = m_password;
        h["defaultQoS"]           = m_defaultQoS;
        h["defaultSubscriptions"] = m_defaultSubscriptions;
        h["autoConnect"]          = m_autoConnect;
        h["clientId"]             = m_clientId;
        h["cleanSession"]         = m_cleanSession;
        h["keepAlive"]            = m_keepAlive;
        return h;
    }

    /**
     * @brief 从 QVariantHash 反序列化连接配置。
     *
     * @param h 配置键值集合。
     * @return 反序列化后的连接配置。
     */
    static ConnectionProfile fromHash(const QVariantHash &h)
    {
        ConnectionProfile p;
        p.m_name                 = h.value("name").toString();
        p.m_host                 = h.value("host").toString();
        p.m_port                 = static_cast<quint16>(h.value("port", kDefaultPort).toUInt());
        p.m_userName             = h.value("userName").toString();
        p.m_password             = h.value("password").toString();
        p.m_defaultQoS           = h.value("defaultQoS", kDefaultQoS).toInt();
        p.m_defaultSubscriptions = h.value("defaultSubscriptions").toStringList();
        p.m_autoConnect          = h.value("autoConnect", false).toBool();
        p.m_clientId             = h.value("clientId").toString();
        p.m_cleanSession         = h.value("cleanSession", true).toBool();
        p.m_keepAlive            = h.value("keepAlive", 60).toInt();
        return p;
    }

    /**
     * @brief 判断配置是否包含必要字段。
     *
     * @return 名称、主机和端口有效时返回 true。
     */
    bool isValid() const
    {
        return !m_name.isEmpty() && !m_host.isEmpty() && m_port > 0;
    }
};

Q_DECLARE_METATYPE(ConnectionProfile)

#endif // CONNECTIONPROFILE_H
