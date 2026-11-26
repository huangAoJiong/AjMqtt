#include "ui/SubscribeWidget.h"
#include "ui_SubscribeWidget.h"

#include <QComboBox>
#include <QBrush>
#include <QColor>
#include <QHeaderView>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QTreeWidget>
#include <QMenu>
#include <QInputDialog>
#include <QUrl>
#include "QMqttTopicFilter"
#include "QMqttTopicName"
#include <QLabel>
#include <QVBoxLayout>

#include "config/ConfigConstants.h"
#include "ui/FilterWidget.h"
#include "ui/MessageLogWidget.h"
#include "logging/MessageStore.h"

SubscribeWidget::SubscribeWidget(QWidget *parent)
    : QWidget(parent), m_ui(new Ui::SubscribeWidget)
{
    m_ui->setupUi(this);
    m_ui->subscribedList->setHeaderLabels({
        QStringLiteral("主题名称 / 过滤器"),
        QStringLiteral("消息数")
    });
    m_ui->subscribedList->setColumnCount(2);
    m_ui->subscribedList->header()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_ui->subscribedList->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_ui->subscribedList->header()->setStretchLastSection(false);
    m_ui->subscribedList->setColumnWidth(0, 220);
    m_ui->subscribedList->setContextMenuPolicy(Qt::CustomContextMenu);

    connect(m_ui->subscribeButton, &QPushButton::clicked, this, &SubscribeWidget::sltSubscribeClicked);
    connect(m_ui->subscribeTopicInput, &QLineEdit::returnPressed, this, &SubscribeWidget::sltSubscribeClicked);
    connect(m_ui->unsubscribeButton, &QPushButton::clicked, this, &SubscribeWidget::sltUnsubscribeClicked);
    connect(m_ui->subscribedList, &QTreeWidget::currentItemChanged,
            this, &SubscribeWidget::sltSubscribedItemChanged);
    connect(m_ui->messageLogWidget->messageStore(), &MessageStore::sigRecordAdded,
            this, &SubscribeWidget::sltStoreRecordAdded);
    connect(m_ui->messageLogWidget->messageStore(), &MessageStore::sigCleared,
            this, &SubscribeWidget::resetAllTopicCounts);
    connect(m_ui->subscribedList, &QTreeWidget::customContextMenuRequested,
            this, &SubscribeWidget::sltSubscriptionContextMenu);
    m_ui->unsubscribeButton->hide();
    m_ui->mainSplitter->setStretchFactor(0, 0);
    m_ui->mainSplitter->setStretchFactor(1, 1);
    m_ui->mainSplitter->setSizes({300, 650});

    m_ui->mainSplitter->setStretchFactor(0, 0);
    m_ui->mainSplitter->setStretchFactor(1, 1);
    m_ui->mainSplitter->setSizes({300, 600});
}

SubscribeWidget::~SubscribeWidget() { savePlans(); delete m_ui; }

QStringList SubscribeWidget::subscribedTopics() const { return m_plans.keys(); }

QStringList SubscribeWidget::activeSubscribedTopics() const
{
    QStringList result;
    for (const auto &plan : m_plans) if (!plan.paused) result.append(plan.topic);
    return result;
}

QList<SubscribeWidget::SubscriptionPlan> SubscribeWidget::subscriptionPlans() const
{
    return m_plans.values();
}

void SubscribeWidget::addSubscribedTopic(const QString &topic, int qos)
{
    const QString normalized = topic.trimmed();
    if (normalized.isEmpty() || !QMqttTopicFilter(normalized).isValid()) return;
    SubscriptionPlan plan = m_plans.value(normalized);
    plan.topic = normalized;
    plan.qos = qBound(0, qos, 2);
    m_plans[normalized] = plan;
    if (!m_topicCounts.contains(normalized)) m_topicCounts[normalized] = 0;
    cacheCurrentTopicCounts();
    addOrUpdateRow(plan);
    savePlans();
}

void SubscribeWidget::resetSubscriptions(const QStringList &topics, int qos)
{
    cacheCurrentTopicCounts();
    m_plans.clear();
    m_topicCounts.clear();
    m_ui->subscribedList->clear();

    for (const QString &topic : topics)
    {
        const QString normalized = topic.trimmed();
        if (normalized.isEmpty() || !QMqttTopicFilter(normalized).isValid())
        {
            continue;
        }

        SubscriptionPlan plan;
        plan.topic = normalized;
        plan.qos = qBound(0, qos, 2);
        plan.paused = false;
        m_plans.insert(normalized, plan);
        m_topicCounts.insert(normalized, 0);
        addOrUpdateRow(plan);
    }

    savePlans();
    cacheCurrentTopicCounts();
}

void SubscribeWidget::mergeDefaultSubscriptions(const QStringList &topics, int qos)
{
    bool changed = false;
    for (const QString &topic : topics)
    {
        const QString normalized = topic.trimmed();
        if (normalized.isEmpty() || !QMqttTopicFilter(normalized).isValid() || m_plans.contains(normalized))
        {
            continue;
        }

        SubscriptionPlan plan;
        plan.topic = normalized;
        plan.qos = qBound(0, qos, 2);
        plan.paused = false;
        m_plans.insert(normalized, plan);
        m_topicCounts.insert(normalized, 0);
        addOrUpdateRow(plan);
        changed = true;
    }

    if (changed)
    {
        cacheCurrentTopicCounts();
        savePlans();
    }
}

void SubscribeWidget::clearSubscriptions()
{
    m_plans.clear();
    m_topicCounts.clear();
    m_ui->subscribedList->clear();
    cacheCurrentTopicCounts();
    savePlans();
}

MessageLogWidget *SubscribeWidget::messageLogWidget() const { return m_ui->messageLogWidget; }
void SubscribeWidget::sltAddMessage(const MessageRecord &record) { m_ui->messageLogWidget->sltAddMessage(record); }
void SubscribeWidget::sltUpdateConnectionNames(const QStringList &names) { m_ui->messageLogWidget->sltUpdateConnectionNames(names); }

void SubscribeWidget::setConnectionName(const QString &name)
{
    if (m_connectionName == name) return;
    if (!m_connectionName.isEmpty())
    {
        cacheCurrentTopicCounts();
        savePlans();
    }
    m_connectionName = name;
    m_ui->messageLogWidget->sltSetConnectionScope(name);
    m_plans.clear();
    m_topicCounts.clear();
    m_ui->subscribedList->clear();
    loadPlans();
}

void SubscribeWidget::sltSubscribeClicked()
{
    const QString topic = m_ui->subscribeTopicInput->text().trimmed();
    const int qos = m_ui->subscribeQosCombo->currentIndex();
    if (topic.isEmpty() || !QMqttTopicFilter(topic).isValid()) return;
    addSubscribedTopic(topic, qos);
    m_plans[topic].alias = m_ui->subscribeAliasInput->text().trimmed();
    addOrUpdateRow(m_plans.value(topic));
    savePlans();
    m_ui->subscribeTopicInput->clear();
    m_ui->subscribeAliasInput->clear();
    emit sigSubscribeRequested(topic, qos);
}

void SubscribeWidget::sltUnsubscribeClicked()
{
    auto *item = m_ui->subscribedList->currentItem();
    const QString topic = topicForItem(item);
    if (topic.isEmpty()) return;
    m_plans.remove(topic);
    m_topicCounts.remove(topic);
    cacheCurrentTopicCounts();
    delete m_ui->subscribedList->takeTopLevelItem(m_ui->subscribedList->indexOfTopLevelItem(item));
    savePlans();
    emit sigUnsubscribeRequested(topic);
}

void SubscribeWidget::addOrUpdateRow(const SubscriptionPlan &plan)
{
    QTreeWidgetItem *item = nullptr;
    for (int i = 0; i < m_ui->subscribedList->topLevelItemCount(); ++i)
        if (topicForItem(m_ui->subscribedList->topLevelItem(i)) == plan.topic)
            item = m_ui->subscribedList->topLevelItem(i);
    if (!item)
    {
        item = new QTreeWidgetItem(m_ui->subscribedList);
        item->setData(0, Qt::UserRole, plan.topic);
    }

    if (QWidget *oldRow = m_ui->subscribedList->itemWidget(item, 0))
    {
        m_ui->subscribedList->removeItemWidget(item, 0);
        oldRow->deleteLater();
    }

    auto *row = new QWidget(m_ui->subscribedList);
    row->setObjectName(QStringLiteral("subscriptionRow"));
    row->setProperty("paused", plan.paused);
    auto *layout = new QVBoxLayout(row);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(1);
    auto *topicLabel = new QLabel(plan.topic, row);
    topicLabel->setObjectName(QStringLiteral("subscriptionTopicLabel"));
    topicLabel->setProperty("paused", plan.paused);
    QFont topicFont = topicLabel->font();
    topicFont.setPointSize(qMax(12, topicFont.pointSize() + 2));
    topicFont.setBold(true);
    topicLabel->setFont(topicFont);
    layout->addWidget(topicLabel);
    if (!plan.alias.isEmpty())
    {
        auto *aliasLabel = new QLabel(plan.alias, row);
        aliasLabel->setObjectName(QStringLiteral("subscriptionAliasLabel"));
        aliasLabel->setProperty("paused", plan.paused);
        QFont aliasFont = aliasLabel->font();
        aliasFont.setPointSize(qMax(9, aliasFont.pointSize() - 1));
        aliasLabel->setFont(aliasFont);
        layout->addWidget(aliasLabel);
    }
    row->setEnabled(true);
    row->style()->unpolish(row);
    row->style()->polish(row);
    item->setSizeHint(0, QSize(180, plan.alias.isEmpty() ? 42 : 62));
    m_ui->subscribedList->setItemWidget(item, 0, row);
    item->setText(1, QString::number(m_topicCounts.value(plan.topic)));
    item->setToolTip(0, plan.paused ? QStringLiteral("已暂停")
                                    : QStringLiteral("接收中"));
    item->setForeground(0, plan.paused ? Qt::gray : palette().text().color());
    item->setBackground(0, plan.paused ? QColor(120, 120, 120, 45) : QBrush());
    item->setBackground(1, plan.paused ? QColor(120, 120, 120, 45) : QBrush());
    m_ui->subscribedList->doItemsLayout();
    m_ui->subscribedList->viewport()->update();

}

void SubscribeWidget::sltSubscriptionContextMenu(const QPoint &position)
{
    QTreeWidgetItem *item = m_ui->subscribedList->itemAt(position);
    const QString topic = topicForItem(item);
    if (topic.isEmpty()) return;
    const SubscriptionPlan plan = m_plans.value(topic);
    QMenu menu(this);
    QAction *edit = menu.addAction(QStringLiteral("编辑别名"));
    QAction *pause = menu.addAction(plan.paused ? QStringLiteral("继续订阅")
                                                : QStringLiteral("暂停订阅"));
    QAction *remove = menu.addAction(QStringLiteral("取消订阅"));
    QAction *chosen = menu.exec(m_ui->subscribedList->viewport()->mapToGlobal(position));
    if (chosen == edit)
    {
        bool ok = false;
        QString alias = QInputDialog::getText(this, QStringLiteral("编辑主题"),
                                              QStringLiteral("显示别名："),
                                              QLineEdit::Normal, plan.alias, &ok).trimmed();
        if (ok) { m_plans[topic].alias = alias; addOrUpdateRow(m_plans.value(topic)); savePlans(); }
    }
    else if (chosen == pause) setPaused(topic, !plan.paused);
    else if (chosen == remove)
    {
        m_ui->subscribedList->setCurrentItem(item);
        sltUnsubscribeClicked();
    }
}

void SubscribeWidget::setPaused(const QString &topic, bool paused)
{
    if (!m_plans.contains(topic)) return;
    m_plans[topic].paused = paused;
    addOrUpdateRow(m_plans.value(topic));
    savePlans();
    emit sigSubscriptionPaused(topic, paused, m_plans.value(topic).qos);
}

void SubscribeWidget::sltSubscribedItemChanged(QTreeWidgetItem *, QTreeWidgetItem *) { refreshFilterFromSelection(); }

void SubscribeWidget::sltStoreRecordAdded(const MessageRecord &record)
{
    if (record.m_connectionName != m_connectionName) return;
    for (auto it = m_plans.cbegin(); it != m_plans.cend(); ++it)
    {
        if (QMqttTopicFilter(it.key()).match(QMqttTopicName(record.m_topic)))
        {
            ++m_topicCounts[it.key()];
            cacheCurrentTopicCounts();
            updateTopicCountDisplay(it.key());
        }
    }
}

void SubscribeWidget::refreshFilterFromSelection()
{
    const QString topic = topicForItem(m_ui->subscribedList->currentItem());
    if (topic.isEmpty()) return;
    FilterRule rule;
    rule.m_topicFilter = topic;
    m_ui->messageLogWidget->filterWidget()->setFilter(rule);
}

void SubscribeWidget::updateTopicCountDisplay(const QString &topic)
{
    if (m_plans.contains(topic)) addOrUpdateRow(m_plans.value(topic));
}

void SubscribeWidget::resetAllTopicCounts()
{
    for (auto it = m_topicCounts.begin(); it != m_topicCounts.end(); ++it) it.value() = 0;
    cacheCurrentTopicCounts();
    for (const auto &plan : m_plans) addOrUpdateRow(plan);
}

void SubscribeWidget::cacheCurrentTopicCounts()
{
    if (m_connectionName.isEmpty())
    {
        return;
    }
    m_topicCountsByConnection[m_connectionName] = m_topicCounts;
}

void SubscribeWidget::loadPlans()
{
    if (m_connectionName.isEmpty()) return;
    const QHash<QString, int> cachedCounts = m_topicCountsByConnection.value(m_connectionName);
    QSettings s(ConfigConstants::kOrgName, ConfigConstants::kAppName);
    const QString key = QStringLiteral("workspaces/%1/subscriptions")
        .arg(QString::fromLatin1(QUrl::toPercentEncoding(m_connectionName)));
    const int count = s.beginReadArray(key);
    for (int i = 0; i < count; ++i)
    {
        s.setArrayIndex(i);
        SubscriptionPlan plan;
        plan.topic = s.value(QStringLiteral("topic")).toString();
        plan.alias = s.value(QStringLiteral("alias")).toString();
        plan.qos = s.value(QStringLiteral("qos"), 0).toInt();
        plan.paused = s.value(QStringLiteral("paused"), false).toBool();
        if (!plan.topic.isEmpty() && QMqttTopicFilter(plan.topic).isValid())
        {
            m_plans[plan.topic] = plan;
            m_topicCounts[plan.topic] = cachedCounts.value(plan.topic, 0);
            addOrUpdateRow(plan);
        }
    }
    s.endArray();
}

void SubscribeWidget::savePlans() const
{
    if (m_connectionName.isEmpty()) return;
    QSettings s(ConfigConstants::kOrgName, ConfigConstants::kAppName);
    const QString key = QStringLiteral("workspaces/%1/subscriptions")
        .arg(QString::fromLatin1(QUrl::toPercentEncoding(m_connectionName)));
    s.beginWriteArray(key, m_plans.size());
    int i = 0;
    for (const auto &plan : m_plans)
    {
        s.setArrayIndex(i++);
        s.setValue(QStringLiteral("topic"), plan.topic);
        s.setValue(QStringLiteral("alias"), plan.alias);
        s.setValue(QStringLiteral("qos"), plan.qos);
        s.setValue(QStringLiteral("paused"), plan.paused);
    }
    s.endArray();
}

QString SubscribeWidget::topicForItem(const QTreeWidgetItem *item) const
{
    return item ? item->data(0, Qt::UserRole).toString() : QString();
}



