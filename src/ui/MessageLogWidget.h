#ifndef MESSAGELOGWIDGET_H
#define MESSAGELOGWIDGET_H

#include <QWidget>

#include "domain/MessageRecord.h"
#include "domain/FilterRule.h"
#include "logging/MessageStore.h"
#include "logging/MessageFilterEngine.h"

class QStandardItemModel;
class QTimer;

namespace Ui
{
class MessageLogWidget;
}

class FilterWidget;

/**
 * @brief 消息日志面板。
 *
 * 包含过滤条件、消息表格和消息详情区。内部通过 MessageStore 保存消息，
 * 通过 MessageFilterEngine 执行过滤，并使用定时批量刷新降低高频消息
 * 到达时的 UI 刷新压力。
 */
class MessageLogWidget : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief 构造消息日志面板。
     *
     * @param parent Qt 父对象。
     */
    explicit MessageLogWidget(QWidget *parent = nullptr);

    /**
     * @brief 析构消息日志面板并释放界面资源。
     */
    ~MessageLogWidget() override;

    /**
     * @brief 获取内部消息存储对象。
     *
     * @return 消息存储对象指针。
     */
    MessageStore *messageStore() const;

    /**
     * @brief 获取过滤控件。
     *
     * @return 过滤控件指针。
     */
    FilterWidget *filterWidget() const;

public slots:
    /**
     * @brief 添加一条消息记录。
     *
     * @param record 消息记录。
     */
    void sltAddMessage(const MessageRecord &record);

    /**
     * @brief 清空消息列表和详情区。
     */
    void sltClearMessages();

    /**
     * @brief 更新过滤控件可用连接列表。
     *
     * @param names 连接名称列表。
     */
    void sltUpdateConnectionNames(const QStringList &names);

    /**
     * @brief 设置当前日志显示的连接作用域。
     *
     * 空字符串表示显示全部连接的消息。
     *
     * @param connectionName 连接名称。
     */
    void sltSetConnectionScope(const QString &connectionName);

private slots:
    // 过滤条件变化后触发表格重建。
    void sltFilterChanged(const FilterRule &rule);

    // 收到新消息后放入待刷新队列。
    void sltStoreRecordAdded(const MessageRecord &record);

    // 消息存储清空后同步清理表格。
    void sltStoreCleared();

    // 定时批量刷新待显示消息。
    void sltFlushPendingRecords();

    // 表格当前行变化后更新详情区。
    void sltTableSelectionChanged();

    void sltExportMessages();

private:
    // 初始化表格模型。
    void setupModel();

    // 安排下一次批量刷新。
    void scheduleFlush();

    // 根据当前过滤规则重建整张表。
    void rebuildTable();

    // 将一批消息追加到表格。
    void appendRecords(const QList<MessageRecord> &records);

    // 在详情区显示负载，并高亮当前关键字过滤条件。
    void showPayload(const QString &payload);

    // 组合界面过滤条件和连接作用域。
    FilterRule effectiveRule() const;

    // 消息存储对象。
    QList<MessageRecord> exportableRecords() const;

    QString formatPayloadForDisplay(const QString &payload) const;

    bool exportCsvFile(const QString &filePath, const QList<MessageRecord> &records) const;

    MessageStore *m_messageStore;

    // 消息过滤引擎。
    MessageFilterEngine m_filterEngine;

    // 当前界面过滤规则。
    FilterRule m_currentRule;

    // 当前连接作用域。
    QString m_connectionScope;

    // 待批量刷新到表格的消息缓存。
    QList<MessageRecord> m_pendingRecords;

    // 是否需要在下一次刷新时重建整张表。
    bool m_forceRebuild = false;

    // 批量刷新定时器。
    QTimer *m_flushTimer;

    // 消息表格数据模型。
    QStandardItemModel *m_model;

    // 消息日志界面对象。
    Ui::MessageLogWidget *m_ui;

    // JSON 格式化开关。
    bool m_jsonFormatEnabled = false;

    // 自动滚动到最新消息开关。
    bool m_autoScrollEnabled = true;
};

#endif // MESSAGELOGWIDGET_H
