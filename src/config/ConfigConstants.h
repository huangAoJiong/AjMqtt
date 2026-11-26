#ifndef CONFIGCONSTANTS_H
#define CONFIGCONSTANTS_H

#include <QString>

/**
 * @brief 配置持久化使用的键名常量。
 *
 * 所有 QSettings 键名集中在此处定义，避免魔法字符串散落在代码中。
 */
namespace ConfigConstants
{

// 组织名与应用名，用于 QSettings。
inline const QString kOrgName = QStringLiteral("AjMqtt");
inline const QString kAppName = QStringLiteral("AjMqttTool");

// 连接配置相关键。
inline const QString kProfiles = QStringLiteral("profiles");
inline const QString kCount = QStringLiteral("profileCount");
inline const QString kEntry = QStringLiteral("profile_%1");

// 最近连接相关键。
inline const QString kRecentList = QStringLiteral("recentConnections");
inline const QString kMaxRecent = QStringLiteral("maxRecentCount");
inline const int kDefaultMaxRecent = 10;

// 窗口状态相关键。
inline const QString kWindowState = QStringLiteral("windowState");
inline const QString kWindowGeometry = QStringLiteral("windowGeometry");

// 主题相关键。
inline const QString kThemeKey = QStringLiteral("theme");
inline const QString kSaveLogEnabled = QStringLiteral("saveLogEnabled");
inline const QString kLogFileMaxSizeMb = QStringLiteral("logFileMaxSizeMb");
inline const QString kLogFileBackupCount = QStringLiteral("logFileBackupCount");

} // namespace ConfigConstants

#endif // CONFIGCONSTANTS_H
