#ifndef FILTERWIDGET_H
#define FILTERWIDGET_H

#include <QWidget>

#include "domain/FilterRule.h"

namespace Ui
{
class FilterWidget;
}

/**
 * @brief 消息过滤条件控件。
 *
 * 提供主题、关键字、连接名称和时间范围等结构化过滤输入。
 * 用户调整条件后通过 sigFilterChanged 通知外部刷新过滤结果。
 */
class FilterWidget : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief 构造过滤控件。
     *
     * @param parent Qt 父对象。
     */
    explicit FilterWidget(QWidget *parent = nullptr);

    /**
     * @brief 析构过滤控件并释放界面资源。
     */
    ~FilterWidget() override;

    /**
     * @brief 获取当前过滤规则。
     *
     * @return 当前界面条件对应的过滤规则。
     */
    FilterRule currentRule() const;

    /**
     * @brief 重置全部过滤条件。
     */
    void resetFilter();

    /**
     * @brief 设置可用于连接过滤的连接名称列表。
     *
     * @param names 连接名称列表。
     */
    void setConnectionNames(const QStringList &names);

    /**
     * @brief 以编程方式设置过滤规则。
     *
     * @param rule 目标过滤规则。
     */
    void setFilter(const FilterRule &rule);

signals:
    /**
     * @brief 过滤条件变化时发出。
     *
     * @param rule 最新过滤规则。
     */
    void sigFilterChanged(const FilterRule &rule);

private slots:
    // 响应界面控件变化并发出过滤信号。
    void sltFilterChanged();

private:
    // 过滤控件界面对象。
    Ui::FilterWidget *m_ui;
};

#endif // FILTERWIDGET_H
