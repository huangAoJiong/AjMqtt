#ifndef CONNECTIONPROFILESTORE_H
#define CONNECTIONPROFILESTORE_H

#include <QObject>
#include <QList>
#include <QStringList>

#include "domain/ConnectionProfile.h"

/**
 * @brief 连接配置持久化仓库。
 *
 * 负责将多条 ConnectionProfile 保存到本地 QSettings，并提供增删改查、
 * 最近连接管理等能力。UI 层通过该类读写配置，不直接操作持久化细节。
 */
class ConnectionProfileStore : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 构造连接配置仓库。
     *
     * @param parent Qt 父对象。
     */
    explicit ConnectionProfileStore(QObject *parent = nullptr);

    /**
     * @brief 获取所有连接配置。
     *
     * @return 当前持久化的连接配置列表。
     */
    QList<ConnectionProfile> allProfiles() const;

    /**
     * @brief 按名称查找连接配置。
     *
     * @param name 连接配置名称。
     * @return 找到时返回对应配置；不存在时返回无效配置。
     */
    ConnectionProfile findByName(const QString &name) const;

    /**
     * @brief 保存连接配置。
     *
     * 同名配置会被覆盖；新名称会作为新配置插入。
     *
     * @param profile 待保存的连接配置。
     * @return 保存成功返回 true，配置无效时返回 false。
     */
    bool saveProfile(const ConnectionProfile &profile);

    /**
     * @brief 更新已存在的连接配置，可同时修改其名称。
     * @param originalName 当前配置名称。
     * @param profile 更新后的配置。
     * @return 更新成功时返回 true；原配置不存在或新名称冲突时返回 false。
     */
    bool updateProfile(const QString &originalName, const ConnectionProfile &profile);

    /**
     * @brief 删除指定名称的连接配置。
     *
     * @param name 连接配置名称。
     * @return 删除成功返回 true，不存在时返回 false。
     */
    bool deleteProfile(const QString &name);

    /**
     * @brief 判断连接配置是否存在。
     *
     * @param name 连接配置名称。
     * @return 存在返回 true。
     */
    bool contains(const QString &name) const;

    /**
     * @brief 获取所有连接配置名称。
     *
     * @return 配置名称列表。
     */
    QStringList profileNames() const;

    /**
     * @brief 获取最近连接名称列表。
     *
     * @return 按最近使用时间降序排列的连接名称列表。
     */
    QStringList recentConnections() const;

    /**
     * @brief 记录一条连接为最近使用。
     *
     * @param name 连接配置名称。
     */
    void addRecentConnection(const QString &name);

    /**
     * @brief 从最近连接列表中移除指定连接。
     *
     * @param name 连接配置名称。
     */
    void removeRecentConnection(const QString &name);

    /**
     * @brief 清空最近连接列表。
     */
    void clearRecentConnections();

signals:
    /**
     * @brief 配置列表变更后发出。
     */
    void sigProfilesChanged();

    /**
     * @brief 最近连接列表变更后发出。
     */
    void sigRecentChanged();

private:
    // 将配置列表写入 QSettings。
    void writeProfiles(const QList<ConnectionProfile> &profiles);
};

#endif // CONNECTIONPROFILESTORE_H
