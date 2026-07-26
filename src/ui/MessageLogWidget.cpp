#include "ui/MessageLogWidget.h"

#include "ui_messagelogwidget.h"

#include <QAbstractItemView>
#include <QHeaderView>
#include <QPushButton>
#include <QTableView>
#include <QStandardItemModel>
#include <QStandardItem>
#include <QTimer>
#include <QItemSelectionModel>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTextEdit>
#include <QTextCursor>
#include <QTextCharFormat>
#include <QColor>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QInputDialog>
#include <QMessageBox>
#include <QRegExp>
#include <QTextStream>

MessageLogWidget::MessageLogWidget(QWidget *parent)
    : QWidget(parent)
    , m_messageStore(new MessageStore(this))
    , m_flushTimer(new QTimer(this))
    , m_model(nullptr)
    , m_ui(new Ui::MessageLogWidget)
{
    m_ui->setupUi(this);
    setupModel();

    m_flushTimer->setSingleShot(true);
    m_flushTimer->setInterval(50);

    connect(m_ui->filterWidget, &FilterWidget::sigFilterChanged,
            this, &MessageLogWidget::sltFilterChanged);
    connect(m_ui->clearMessagesButton, &QPushButton::clicked,
            this, &MessageLogWidget::sltClearMessages);
//    QPushButton *exportMessagesButton = new QPushButton(QStringLiteral("导出 CSV"), this);
//    exportMessagesButton->setObjectName(QStringLiteral("exportMessagesButton"));
//    m_ui->toolLayout->insertWidget(2, exportMessagesButton);
    connect(m_ui->exportMessagesButton, &QPushButton::clicked,
            this, &MessageLogWidget::sltExportMessages);
    connect(m_messageStore, &MessageStore::sigRecordAdded,
            this, &MessageLogWidget::sltStoreRecordAdded);
    connect(m_messageStore, &MessageStore::sigCleared,
            this, &MessageLogWidget::sltStoreCleared);
    connect(m_flushTimer, &QTimer::timeout,
            this, &MessageLogWidget::sltFlushPendingRecords);

    m_ui->messageTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_ui->messageTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_ui->messageTableView->setAlternatingRowColors(true);
    m_ui->messageTableView->setSortingEnabled(true);
    m_ui->messageTableView->verticalHeader()->hide();
    m_ui->messageTableView->horizontalHeader()->setStretchLastSection(true);

    // 琛ㄦ牸閫変腑琛屽彉鍖栨椂鏇存柊璇︽儏
    connect(m_ui->messageTableView->selectionModel(), &QItemSelectionModel::currentChanged,
            this, &MessageLogWidget::sltTableSelectionChanged);

    // 琛ㄦ牸涓庨槄璇诲尯鍙嫋鎷斤紝榛樿姣斾緥 1:4锛堣〃鏍?: 闃呰鍖猴級
    m_ui->tableDetailSplitter->setStretchFactor(0, 1);
    m_ui->tableDetailSplitter->setStretchFactor(1, 4);
    m_ui->tableDetailSplitter->setSizes({100, 400});

    connect(m_ui->payloadDisplayFormatCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int)
    {
        if (m_autoScrollEnabled)
        {
            const int rowCount = m_model->rowCount();
            if (rowCount > 0)
            {
                const QString payload = m_model->item(rowCount - 1, 2)->text();
                showPayload(formatPayloadForDisplay(payload));
            }
            return;
        }
        sltTableSelectionChanged();
    });

    // 自动滚动开关。
    connect(m_ui->autoScrollButton, &QPushButton::toggled, this, [this](bool checked)
    {
        m_autoScrollEnabled = checked;
        m_ui->autoScrollButton->setText(checked
            ? QStringLiteral("切为手动")
            : QStringLiteral("切为自动"));
        if (checked)
        {
                // 切换到自动滚动时显示最新消息的负载。
            int rowCount = m_model->rowCount();
            if (rowCount > 0)
            {
                QString payload = m_model->item(rowCount - 1, 2)->text();
                showPayload(formatPayloadForDisplay(payload));
            }
            m_ui->messageTableView->scrollToBottom();
        }
    });
}

MessageLogWidget::~MessageLogWidget()
{
    delete m_ui;
}

MessageStore *MessageLogWidget::messageStore() const
{
    return m_messageStore;
}

FilterWidget *MessageLogWidget::filterWidget() const
{
    return m_ui->filterWidget;
}

void MessageLogWidget::sltAddMessage(const MessageRecord &record)
{
    m_messageStore->addRecord(record);
}

void MessageLogWidget::sltClearMessages()
{
    m_messageStore->clear();
}

void MessageLogWidget::sltUpdateConnectionNames(const QStringList &names)
{
    m_ui->filterWidget->setConnectionNames(names);
}

void MessageLogWidget::sltSetConnectionScope(const QString &connectionName)
{
    if (m_connectionScope == connectionName) return;
    m_connectionScope = connectionName;
    m_forceRebuild = true;
    scheduleFlush();
}

void MessageLogWidget::sltFilterChanged(const FilterRule &rule)
{
    m_currentRule = rule;
    showPayload(m_ui->messageDetail->toPlainText());
    m_forceRebuild = true;
    scheduleFlush();
}

void MessageLogWidget::sltStoreRecordAdded(const MessageRecord &record)
{
    m_pendingRecords.append(record);
    scheduleFlush();
}

void MessageLogWidget::sltStoreCleared()
{
    m_pendingRecords.clear();
    m_forceRebuild = false;
    m_flushTimer->stop();
    m_model->removeRows(0, m_model->rowCount());
    m_ui->messageDetail->clear();
}

void MessageLogWidget::sltExportMessages()
{
    const QList<MessageRecord> records = exportableRecords();
    if (records.isEmpty())
    {
        QMessageBox::information(this, QStringLiteral("导出 CSV"), QStringLiteral("当前连接没有可导出的接收消息。"));
        return;
    }

    const QStringList modes{QStringLiteral("保存成一个文件"), QStringLiteral("按照主题保存")};
    bool ok = false;
    const QString mode = QInputDialog::getItem(this, QStringLiteral("导出 CSV"),
                                               QStringLiteral("保存方式："), modes, 0, false, &ok);
    if (!ok)
    {
        return;
    }

    if (mode == modes.first())
    {
        QString filePath = QFileDialog::getSaveFileName(this, QStringLiteral("导出消息"),
                                                        QStringLiteral("mqtt_messages.csv"),
                                                        QStringLiteral("CSV 文件 (*.csv)"));
        if (filePath.isEmpty())
        {
            return;
        }
        if (!filePath.endsWith(QStringLiteral(".csv"), Qt::CaseInsensitive))
        {
            filePath += QStringLiteral(".csv");
        }
        if (!exportCsvFile(filePath, records))
        {
            QMessageBox::warning(this, QStringLiteral("导出 CSV"), QStringLiteral("写入文件失败：%1").arg(filePath));
        }
        return;
    }

    const QString dirPath = QFileDialog::getExistingDirectory(this, QStringLiteral("选择导出目录"));
    if (dirPath.isEmpty())
    {
        return;
    }

    QHash<QString, QList<MessageRecord>> byTopic;
    for (const auto &record : records)
    {
        byTopic[record.m_topic].append(record);
    }

    int failed = 0;
    QDir dir(dirPath);
    for (auto it = byTopic.cbegin(); it != byTopic.cend(); ++it)
    {
        QString fileName = it.key();
        fileName.replace(QRegExp(QStringLiteral("[\\\\/:*?\"<>|]")), QStringLiteral("_"));
        if (fileName.isEmpty())
        {
            fileName = QStringLiteral("topic");
        }
        if (!exportCsvFile(dir.filePath(fileName + QStringLiteral(".csv")), it.value()))
        {
            ++failed;
        }
    }

    if (failed > 0)
    {
        QMessageBox::warning(this, QStringLiteral("导出 CSV"), QStringLiteral("有 %1 个主题文件写入失败。").arg(failed));
    }
}

void MessageLogWidget::sltFlushPendingRecords()
{
    if (m_forceRebuild)
    {
        rebuildTable();
        return;
    }

    if (m_pendingRecords.isEmpty())
    {
        return;
    }

    const int kMaxBatchSize = 300;
    const int batchSize = qMin(kMaxBatchSize, m_pendingRecords.size());
    QList<MessageRecord> batch = m_pendingRecords.mid(0, batchSize);
    m_pendingRecords.erase(
        m_pendingRecords.begin(),
        m_pendingRecords.begin() + batchSize
    );

    appendRecords(m_filterEngine.filter(batch, effectiveRule()));

    if (!m_pendingRecords.isEmpty())
    {
        scheduleFlush();
    }
}

void MessageLogWidget::setupModel()
{
    // 表格列定义。
    QStringList headers;
    headers << QStringLiteral("时间戳")
            << QStringLiteral("主题")
            << QStringLiteral("负载");

    m_model = new QStandardItemModel(0, headers.size(), this);
    m_model->setHorizontalHeaderLabels(headers);

    m_ui->messageTableView->setModel(m_model);

    // 鍒楀璁剧疆
    m_ui->messageTableView->setColumnWidth(0, 170);  // 鏃堕棿鎴?    m_ui->messageTableView->setColumnWidth(1, 220);  // 涓婚
}

void MessageLogWidget::scheduleFlush()
{
    if (!m_flushTimer->isActive())
    {
        m_flushTimer->start();
    }
}

void MessageLogWidget::rebuildTable()
{
    QList<MessageRecord> filtered = m_filterEngine.filter(
        m_messageStore->allRecords(),
        effectiveRule()
    );

    m_forceRebuild = false;
    m_pendingRecords.clear();

    const bool sortingEnabled = m_ui->messageTableView->isSortingEnabled();
    const int sortColumn = m_ui->messageTableView->horizontalHeader()->sortIndicatorSection();
    const Qt::SortOrder sortOrder = m_ui->messageTableView->horizontalHeader()->sortIndicatorOrder();

    if (sortingEnabled)
    {
        m_ui->messageTableView->setSortingEnabled(false);
    }

    m_model->removeRows(0, m_model->rowCount());
    appendRecords(filtered);

    if (sortingEnabled)
    {
        m_ui->messageTableView->setSortingEnabled(true);
        if (sortColumn >= 0)
        {
            m_ui->messageTableView->sortByColumn(sortColumn, sortOrder);
        }
    }
}

void MessageLogWidget::appendRecords(const QList<MessageRecord> &records)
{
    if (records.isEmpty())
    {
        return;
    }

    const bool sortingEnabled = m_ui->messageTableView->isSortingEnabled();
    const int sortColumn = m_ui->messageTableView->horizontalHeader()->sortIndicatorSection();
    const Qt::SortOrder sortOrder = m_ui->messageTableView->horizontalHeader()->sortIndicatorOrder();

    if (sortingEnabled)
    {
        m_ui->messageTableView->setSortingEnabled(false);
    }

    for (const auto &record : records)
    {
        QList<QStandardItem *> rowItems;
        rowItems.reserve(3);

        auto makeItem = [](const QString &text)
        {
            auto *item = new QStandardItem(text);
            item->setEditable(false);
            return item;
        };

        rowItems.append(makeItem(record.m_timestamp.toString("yyyy-MM-dd HH:mm:ss.zzz")));
        rowItems.append(makeItem(record.m_topic));
        rowItems.append(makeItem(record.m_displayText));

        m_model->appendRow(rowItems);
    }

    if (sortingEnabled)
    {
        m_ui->messageTableView->setSortingEnabled(true);
        if (sortColumn >= 0)
        {
            m_ui->messageTableView->sortByColumn(sortColumn, sortOrder);
        }
    }

    if (m_autoScrollEnabled)
    {
        // 自动滚动到最新行。
        m_ui->messageTableView->scrollToBottom();

        // 自动在详情区显示最新消息的负载。
        const MessageRecord &last = records.last();
        showPayload(formatPayloadForDisplay(last.m_displayText));
    }
}

void MessageLogWidget::sltTableSelectionChanged()
{
    // 自动滚动模式下，详情区由最新消息驱动，不响应表格选中。
    if (m_autoScrollEnabled)
    {
        return;
    }
    QModelIndex current = m_ui->messageTableView->currentIndex();
    if (!current.isValid())
    {
        m_ui->messageDetail->clear();
        return;
    }

    // 直接读取“负载”列的文本。
    int row = current.row();
    QString payload = m_model->item(row, 2) ? m_model->item(row, 2)->text() : QString();

    showPayload(formatPayloadForDisplay(payload));
}

void MessageLogWidget::showPayload(const QString &payload)
{
    m_ui->messageDetail->setPlainText(payload);
    QList<QTextEdit::ExtraSelection> selections;
    const QString keyword = m_currentRule.m_keyword;
    if (!keyword.isEmpty())
    {
        int from = 0;
        while ((from = payload.indexOf(keyword, from, Qt::CaseInsensitive)) >= 0)
        {
            QTextEdit::ExtraSelection selection;
            selection.cursor = m_ui->messageDetail->textCursor();
            selection.cursor.setPosition(from);
            selection.cursor.setPosition(from + keyword.size(), QTextCursor::KeepAnchor);
            selection.format.setBackground(QColor(255, 220, 80));
            selection.format.setForeground(Qt::black);
            selections.append(selection);
            from += keyword.size();
        }
    }
    m_ui->messageDetail->setExtraSelections(selections);
}

QString MessageLogWidget::formatPayloadForDisplay(const QString &payload) const
{
    switch (m_ui->payloadDisplayFormatCombo->currentIndex())
    {
        case 1:
        {
            QJsonParseError error;
            const QJsonDocument doc = QJsonDocument::fromJson(payload.toUtf8(), &error);
            if (error.error == QJsonParseError::NoError && !doc.isNull())
            {
                return QString::fromUtf8(doc.toJson(QJsonDocument::Indented));
            }
            return payload;
        }
        case 2:
            return QString::fromLatin1(payload.toUtf8().toHex(' ')).toUpper();
        case 3:
            return QString::fromLatin1(payload.toUtf8().toBase64());
        default:
            return payload;
    }
}

FilterRule MessageLogWidget::effectiveRule() const
{
    FilterRule rule = m_currentRule;
    if (!m_connectionScope.isEmpty())
    {
        rule.m_connectionName = m_connectionScope;
        rule.m_logicOp = FilterRule::LogicOp::And;
    }
    return rule;
}

QList<MessageRecord> MessageLogWidget::exportableRecords() const
{
    QList<MessageRecord> records;
    for (const auto &record : m_messageStore->allRecords())
    {
        if (record.m_direction != MessageRecord::Direction::Received)
        {
            continue;
        }
        if (!m_connectionScope.isEmpty() && record.m_connectionName != m_connectionScope)
        {
            continue;
        }
        records.append(record);
    }
    return records;
}

bool MessageLogWidget::exportCsvFile(const QString &filePath, const QList<MessageRecord> &records) const
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
    {
        return false;
    }

    auto csv = [](QString value)
    {
        value.replace(QStringLiteral("\""), QStringLiteral("\"\""));
        return QStringLiteral("\"%1\"").arg(value);
    };

    QTextStream out(&file);
    out.setCodec("UTF-8");
    out << QString::fromUtf8("\xEF\xBB\xBF");
    out << "timestamp,connection,topic,qos,retain,payload\n";
    for (const auto &record : records)
    {
        out << csv(record.m_timestamp.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")))
            << ',' << csv(record.m_connectionName)
            << ',' << csv(record.m_topic)
            << ',' << record.m_qos
            << ',' << (record.m_retain ? QStringLiteral("true") : QStringLiteral("false"))
            << ',' << csv(record.m_displayText)
            << '\n';
    }
    return true;
}

