#include "ui/FilterWidget.h"

#include <QDateTime>
#include <QPushButton>

#include "ui_filterwidget.h"

FilterWidget::FilterWidget(QWidget *parent)
    : QWidget(parent)
    , m_ui(new Ui::FilterWidget)
{
    m_ui->setupUi(this);

    connect(m_ui->enableTopicCheck, &QCheckBox::toggled,
            m_ui->filterTopicEdit, &QWidget::setEnabled);
    connect(m_ui->enableKeywordCheck, &QCheckBox::toggled,
            m_ui->filterKeywordEdit, &QWidget::setEnabled);
//    connect(m_ui->enableConnectionCheck, &QCheckBox::toggled,
//            m_ui->filterConnectionComboBox, &QWidget::setEnabled);
    connect(m_ui->enableTimeRangeCheck, &QCheckBox::toggled,
            m_ui->filterFromDateTime, &QWidget::setEnabled);
    connect(m_ui->enableTimeRangeCheck, &QCheckBox::toggled,
            m_ui->filterToDateTime, &QWidget::setEnabled);
    connect(m_ui->enableTopicCheck, &QCheckBox::toggled,
            this, &FilterWidget::sltFilterChanged);
    connect(m_ui->enableKeywordCheck, &QCheckBox::toggled,
            this, &FilterWidget::sltFilterChanged);
//    connect(m_ui->enableConnectionCheck, &QCheckBox::toggled,
//            this, &FilterWidget::sltFilterChanged);
    connect(m_ui->enableTimeRangeCheck, &QCheckBox::toggled,
            this, &FilterWidget::sltFilterChanged);

    connect(m_ui->filterTopicEdit, &QLineEdit::textChanged,
            this, &FilterWidget::sltFilterChanged);
    connect(m_ui->filterKeywordEdit, &QLineEdit::textChanged,
            this, &FilterWidget::sltFilterChanged);
//    connect(m_ui->filterConnectionComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
//            this, &FilterWidget::sltFilterChanged);
    connect(m_ui->filterFromDateTime, &QDateTimeEdit::dateTimeChanged,
            this, &FilterWidget::sltFilterChanged);
    connect(m_ui->filterToDateTime, &QDateTimeEdit::dateTimeChanged,
            this, &FilterWidget::sltFilterChanged);

    connect(m_ui->resetFilterButton, &QPushButton::clicked,
            this, &FilterWidget::resetFilter);

    resetFilter();
}

FilterWidget::~FilterWidget()
{
    delete m_ui;
}

FilterRule FilterWidget::currentRule() const
{
    FilterRule rule;

    if (m_ui->enableTopicCheck->isChecked() && !m_ui->filterTopicEdit->text().isEmpty())
    {
        rule.m_topicFilter = m_ui->filterTopicEdit->text().trimmed();
    }

    if (m_ui->enableKeywordCheck->isChecked() && !m_ui->filterKeywordEdit->text().isEmpty())
    {
        rule.m_keyword = m_ui->filterKeywordEdit->text().trimmed();
    }

//    if (m_ui->enableConnectionCheck->isChecked() && m_ui->filterConnectionComboBox->currentIndex() > 0)
//    {
//        rule.m_connectionName = m_ui->filterConnectionComboBox->currentText();
//    }

    if (m_ui->enableTimeRangeCheck->isChecked())
    {
        rule.m_fromTime = m_ui->filterFromDateTime->dateTime();
        rule.m_toTime   = m_ui->filterToDateTime->dateTime();
    }

    return rule;
}

void FilterWidget::resetFilter()
{
    m_ui->enableTopicCheck->setChecked(false);
    m_ui->enableKeywordCheck->setChecked(false);
//    m_ui->enableConnectionCheck->setChecked(false);
    m_ui->enableTimeRangeCheck->setChecked(false);

    m_ui->filterTopicEdit->clear();
    m_ui->filterKeywordEdit->clear();
//    m_ui->filterConnectionComboBox->setCurrentIndex(0);

    // 榛樿鏃堕棿鑼冨洿涓烘渶杩戜竴灏忔椂
    m_ui->filterFromDateTime->setDateTime(QDateTime::currentDateTime().addSecs(-3600));
    m_ui->filterToDateTime->setDateTime(QDateTime::currentDateTime());

    sltFilterChanged();
}

void FilterWidget::setConnectionNames(const QStringList &names)
{
//    QString current = m_ui->filterConnectionComboBox->currentText();
//    m_ui->filterConnectionComboBox->clear();
//    m_ui->filterConnectionComboBox->addItem(QStringLiteral("鍏ㄩ儴"));
//    m_ui->filterConnectionComboBox->addItems(names);

//    // 鎭㈠褰撳墠閫変腑鐨勯」
//    int idx = m_ui->filterConnectionComboBox->findText(current);
//    if (idx >= 0)
//    {
//        m_ui->filterConnectionComboBox->setCurrentIndex(idx);
//    }
}

void FilterWidget::sltFilterChanged()
{
    emit sigFilterChanged(currentRule());
}

void FilterWidget::setFilter(const FilterRule &rule)
{
    // 涓婚杩囨护
    if (!rule.m_topicFilter.isEmpty())
    {
        m_ui->enableTopicCheck->setChecked(true);
        m_ui->filterTopicEdit->setText(rule.m_topicFilter);
    }
    else
    {
        m_ui->enableTopicCheck->setChecked(false);
        m_ui->filterTopicEdit->clear();
    }

    // 瑙﹀彂杩囨护
    emit sigFilterChanged(currentRule());
}



