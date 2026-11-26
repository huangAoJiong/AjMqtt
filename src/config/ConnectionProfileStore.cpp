#include "config/ConnectionProfileStore.h"
#include "config/ConfigConstants.h"

#include <QSettings>
#include <QVariantList>
#include <QSet>

ConnectionProfileStore::ConnectionProfileStore(QObject *parent)
    : QObject(parent)
{
}

QList<ConnectionProfile> ConnectionProfileStore::allProfiles() const
{
    QList<ConnectionProfile> result;
    QSettings settings(
        ConfigConstants::kOrgName,
        ConfigConstants::kAppName
    );

    int count = settings.value(ConfigConstants::kCount, 0).toInt();
    for (int i = 0; i < count; ++i)
    {
        QString key = ConfigConstants::kEntry.arg(i);
        QVariantHash h = settings.value(key).toHash();
        ConnectionProfile p = ConnectionProfile::fromHash(h);
        if (!p.m_name.isEmpty())
        {
            result.append(p);
        }
    }
    return result;
}

ConnectionProfile ConnectionProfileStore::findByName(const QString &name) const
{
    QList<ConnectionProfile> all = allProfiles();
    for (const auto &p : all)
    {
        if (p.m_name == name)
        {
            return p;
        }
    }
    return ConnectionProfile();
}

bool ConnectionProfileStore::saveProfile(const ConnectionProfile &profile)
{
    if (profile.m_name.isEmpty() || profile.m_host.isEmpty())
    {
        return false;
    }

    QList<ConnectionProfile> all = allProfiles();

    // 查找是否已经存在同名配置，存在则替换。
    bool found = false;
    for (auto &p : all)
    {
        if (p.m_name == profile.m_name)
        {
            p = profile;
            found = true;
            break;
        }
    }
    if (!found)
    {
        all.append(profile);
    }

    writeProfiles(all);
    emit sigProfilesChanged();
    return true;
}

bool ConnectionProfileStore::updateProfile(const QString &originalName, const ConnectionProfile &profile)
{
    if (originalName.isEmpty() || !profile.isValid())
    {
        return false;
    }

    QList<ConnectionProfile> all = allProfiles();
    int originalIndex = -1;
    for (int i = 0; i < all.size(); ++i)
    {
        if (all.at(i).m_name == originalName)
        {
            originalIndex = i;
        }
        else if (all.at(i).m_name == profile.m_name)
        {
            return false;
        }
    }

    if (originalIndex < 0)
    {
        return false;
    }

    all[originalIndex] = profile;
    writeProfiles(all);

    if (originalName != profile.m_name)
    {
        QStringList recent = recentConnections();
        const int recentIndex = recent.indexOf(originalName);
        if (recentIndex >= 0)
        {
            recent[recentIndex] = profile.m_name;
            recent.removeDuplicates();
            QSettings settings(ConfigConstants::kOrgName, ConfigConstants::kAppName);
            settings.setValue(ConfigConstants::kRecentList, recent);
            emit sigRecentChanged();
        }
    }

    emit sigProfilesChanged();
    return true;
}

bool ConnectionProfileStore::deleteProfile(const QString &name)
{
    QList<ConnectionProfile> all = allProfiles();
    const int originalSize = all.size();

    all.erase(
        std::remove_if(all.begin(), all.end(),
            [&](const ConnectionProfile &p)
            {
                return p.m_name == name;
            }),
        all.end()
    );

    const int removedCount = originalSize - all.size();

    if (removedCount == 0)
    {
        return false;
    }

    writeProfiles(all);

    // 同时清理最近连接中的记录。
    removeRecentConnection(name);

    emit sigProfilesChanged();
    return true;
}

bool ConnectionProfileStore::contains(const QString &name) const
{
    return findByName(name).isValid();
}

QStringList ConnectionProfileStore::profileNames() const
{
    QList<ConnectionProfile> all = allProfiles();
    QStringList names;
    for (const auto &p : all)
    {
        names.append(p.m_name);
    }
    return names;
}

QStringList ConnectionProfileStore::recentConnections() const
{
    QSettings settings(
        ConfigConstants::kOrgName,
        ConfigConstants::kAppName
    );
    return settings.value(ConfigConstants::kRecentList).toStringList();
}

void ConnectionProfileStore::addRecentConnection(const QString &name)
{
    QStringList recent = recentConnections();

    // 已存在则移动到最前。
    recent.removeAll(name);
    recent.prepend(name);

    // 限制最近连接数量。
    int maxRecent = ConfigConstants::kDefaultMaxRecent;
    while (recent.size() > maxRecent)
    {
        recent.removeLast();
    }

    QSettings settings(
        ConfigConstants::kOrgName,
        ConfigConstants::kAppName
    );
    settings.setValue(ConfigConstants::kRecentList, recent);
    emit sigRecentChanged();
}

void ConnectionProfileStore::removeRecentConnection(const QString &name)
{
    QStringList recent = recentConnections();
    recent.removeAll(name);

    QSettings settings(
        ConfigConstants::kOrgName,
        ConfigConstants::kAppName
    );
    settings.setValue(ConfigConstants::kRecentList, recent);
    emit sigRecentChanged();
}

void ConnectionProfileStore::clearRecentConnections()
{
    QSettings settings(
        ConfigConstants::kOrgName,
        ConfigConstants::kAppName
    );
    settings.setValue(ConfigConstants::kRecentList, QStringList());
    emit sigRecentChanged();
}

void ConnectionProfileStore::writeProfiles(const QList<ConnectionProfile> &profiles)
{
    QSettings settings(
        ConfigConstants::kOrgName,
        ConfigConstants::kAppName
    );

    settings.setValue(ConfigConstants::kCount, profiles.size());
    for (int i = 0; i < profiles.size(); ++i)
    {
        QString key = ConfigConstants::kEntry.arg(i);
        settings.setValue(key, profiles[i].toHash());
    }
}



