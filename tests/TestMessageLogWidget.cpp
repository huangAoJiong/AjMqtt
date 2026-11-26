#include "TestMessageLogWidget.h"

#include <QComboBox>
#include <QPlainTextEdit>
#include <QTableView>
#include <QtTest/QtTest>

#include "domain/MessageRecord.h"
#include "ui/MessageLogWidget.h"

TestMessageLogWidget::TestMessageLogWidget()
{
}

void TestMessageLogWidget::testBatchedAppendUpdatesTable()
{
    MessageLogWidget widget;
    widget.sltSetConnectionScope(QStringLiteral("测试连接"));
    widget.show();

    MessageRecord record(
        QStringLiteral("测试连接"),
        QStringLiteral("sensor/data"),
        MessageRecord::Direction::Received,
        QByteArrayLiteral("hello")
    );

    for (int i = 0; i < 20; ++i)
    {
        widget.sltAddMessage(record);
    }

    QTest::qWait(120);

    QTableView *tableView = widget.findChild<QTableView *>();
    QVERIFY(tableView != nullptr);
    QVERIFY(tableView->model() != nullptr);
    QCOMPARE(tableView->model()->rowCount(), 20);
}

void TestMessageLogWidget::testConnectionScopeFiltersSharedStore()
{
    MessageLogWidget widget;
    widget.show();

    widget.sltAddMessage(MessageRecord(
        QStringLiteral("连接1"),
        QStringLiteral("sensor/one"),
        MessageRecord::Direction::Received,
        QByteArrayLiteral("payload-1")
    ));
    widget.sltAddMessage(MessageRecord(
        QStringLiteral("连接2"),
        QStringLiteral("sensor/two"),
        MessageRecord::Direction::Received,
        QByteArrayLiteral("payload-2")
    ));

    QTest::qWait(120);

    QTableView *tableView = widget.findChild<QTableView *>();
    QVERIFY(tableView != nullptr);
    QVERIFY(tableView->model() != nullptr);
    QCOMPARE(widget.messageStore()->count(), 2);
    QCOMPARE(tableView->model()->rowCount(), 2);

    widget.sltSetConnectionScope(QStringLiteral("连接1"));
    QTest::qWait(120);
    QCOMPARE(widget.messageStore()->count(), 2);
    QCOMPARE(tableView->model()->rowCount(), 1);
    QCOMPARE(tableView->model()->index(0, 1).data().toString(), QStringLiteral("sensor/one"));

    widget.sltSetConnectionScope(QStringLiteral("连接2"));
    QTest::qWait(120);
    QCOMPARE(widget.messageStore()->count(), 2);
    QCOMPARE(tableView->model()->rowCount(), 1);
    QCOMPARE(tableView->model()->index(0, 1).data().toString(), QStringLiteral("sensor/two"));
}

void TestMessageLogWidget::testPayloadDisplayFormatComboUpdatesDetail()
{
    MessageLogWidget widget;
    widget.show();

    widget.sltAddMessage(MessageRecord(
        QStringLiteral("连接1"),
        QStringLiteral("sensor/json"),
        MessageRecord::Direction::Received,
        QByteArrayLiteral("{\"value\":1}")
    ));

    QTest::qWait(120);

    auto *formatCombo = widget.findChild<QComboBox *>(QStringLiteral("payloadDisplayFormatCombo"));
    auto *detail = widget.findChild<QPlainTextEdit *>(QStringLiteral("messageDetail"));
    QVERIFY(formatCombo != nullptr);
    QVERIFY(detail != nullptr);

    QCOMPARE(detail->toPlainText(), QStringLiteral("{\"value\":1}"));

    formatCombo->setCurrentText(QStringLiteral("JSON"));
    QVERIFY(detail->toPlainText().contains(QStringLiteral("\n")));
    QVERIFY(detail->toPlainText().contains(QStringLiteral("\"value\"")));

    formatCombo->setCurrentText(QStringLiteral("HEX"));
    QCOMPARE(detail->toPlainText(), QStringLiteral("7B 22 76 61 6C 75 65 22 3A 31 7D"));

    formatCombo->setCurrentText(QStringLiteral("Base64"));
    QCOMPARE(detail->toPlainText(), QStringLiteral("eyJ2YWx1ZSI6MX0="));
}



