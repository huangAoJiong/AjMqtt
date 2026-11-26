#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMap>

#include "domain/ConnectionProfile.h"
#include "domain/IMqttSessionAdapter.h"

class QLabel;
class QAction;
class QSpinBox;
class MqttSessionAdapter;
class ConnectionProfileStore;

namespace Ui
{
class MainWindow;
}

/**
 * @brief AjMqtt 主窗口。
 *
 * 负责连接配置列表、发布面板、订阅面板和多个 MQTT 会话之间的协作。
 * 每个连接配置对应独立 MqttSessionAdapter，消息日志按当前连接作用域显示。
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    /**
     * @brief 构造主窗口并初始化界面、配置和信号连接。
     *
     * @param parent Qt 父对象。
     */
    explicit MainWindow(QWidget *parent = nullptr);

    /**
     * @brief 析构主窗口并释放所有 MQTT 会话。
     */
    ~MainWindow() override;

    /**
     * @brief 窗口关闭时保存界面状态。
     *
     * @param event 关闭事件。
     */
    void closeEvent(QCloseEvent *event) override;
private slots:
    // 新建连接配置。
    void sltNewConnection();

    // 编辑当前选中的连接配置。
    void sltEditConnection();

    // 删除当前选中的连接配置。
    void sltDeleteConnection();

    // 复制当前选中的连接配置。
    void sltCopyConnection();

    // 连接当前选中的连接配置。
    void sltConnect();

    // 断开当前选中的连接配置。
    void sltDisconnect();

    // 处理发布面板发出的发布请求。
    void sltPublish(const QStringList &targets, const QString &topic,
                    const QByteArray &payload, int qos, bool retain);

    void sltPublishLogRequested(const QStringList &targets, const QString &topic,
                                const QByteArray &payload, int qos, bool retain,
                                int count, int intervalMs, bool timed);

    // 订阅当前连接上的主题。
    void sltSubscribe(const QString &topic, int qos);

    // 取消订阅当前连接上的主题。
    void sltUnsubscribe(const QString &topic);

    // 处理订阅暂停或恢复。
    void sltSubscriptionPaused(const QString &topic, bool paused, int qos);

    // 处理当前活动会话收到的消息。
    void sltMessageReceived(const MessageRecord &record);

    // 处理当前活动会话状态变化。
    void sltStateChanged(IMqttSessionAdapter::State state);

    // 处理当前活动会话错误。
    void sltError(MqttErrorCode code, const QString &description);

    // 当前连接列表选择变化。
    void sltConnectionSelected();

    // 显示连接项右键菜单。
    void sltConnectionContextMenu(const QPoint &position);

    // 刷新左侧连接配置列表。
    void refreshConnectionList();

    // 根据当前连接状态更新界面可用状态。
    void updateUIState();

    void sltBtnLinkHide();
    void sltBtnLinkShow();
    void sltSaveLogToggled(bool checked);
    void sltLogMaxSizeChanged(int valueMb);
    void sltLogBackupCountChanged(int count);
    void sltThemeAction(QAction *action);

private:
    // 建立主窗口内部信号槽连接。
    void setupConnections();

    void setupLogToolControls();

    void setupThemeMenu();
    void updateThemeMenuSelection();

    // 更新底部状态栏中当前选中连接的状态。
    void updateStatusForSelectedConnection();

    // 更新指定连接卡片的在线状态显示。
    void updateConnectionCardState(const QString &connectionName);

    // 更新右侧面板当前连接名称显示。
    void updateCurrentConnectionDisplay();

    // 将指定会话状态同步到当前界面。
    void synchronizeSession(MqttSessionAdapter *session);

    // 同步所有已连接会话的 UI 状态。
    void synchronizeConnectedSessions();

    // 更新发布面板可用目标连接。
    void updatePublishTargets();

    // 保存窗口设置。
    void saveSettings();

    // 恢复窗口设置。
    void restoreSettings();

    // 绑定当前活动 MQTT 会话。
    void bindSession(MqttSessionAdapter *session);

    // 解除当前活动 MQTT 会话绑定。
    void unbindSession();

    // 获取或创建指定连接名称对应的会话。
    MqttSessionAdapter *getOrCreateSession(const QString &name);

    // 判断当前连接列表是否有有效选中项。
    bool isCurrentConnectionSelected() const;

    // 获取当前选中的连接名称。
    QString selectedConnectionName() const;

    // 获取指定连接名称对应的会话状态。
    IMqttSessionAdapter::State sessionStateForConnection(const QString &connectionName) const;

    bool saveLogEnabled() const;

    void logTextIfEnabled(const QString &message) const;

    void applyLogSettings();

private:
    // 连接配置仓库。
    ConnectionProfileStore *m_profileStore;

    // 连接名称到 MQTT 会话的映射。
    QMap<QString, MqttSessionAdapter *> m_sessions;

    // 当前活动会话。
    MqttSessionAdapter *m_activeSession = nullptr;

    // 当前选中的连接配置。
    ConnectionProfile m_currentProfile;

    // 主窗口界面对象。
    Ui::MainWindow *m_ui;

    // 底部状态栏状态标签。
    QLabel *m_statusLabel;

    // 底部状态栏当前连接名称标签。
    QLabel *m_connectionNameLabel;
    int m_leftPanelLastWidth = 250;
    bool m_saveLogEnabled = false;
    QSpinBox *m_logMaxSizeSpinBox = nullptr;
    QSpinBox *m_logBackupCountSpinBox = nullptr;
};

#endif // MAINWINDOW_H
