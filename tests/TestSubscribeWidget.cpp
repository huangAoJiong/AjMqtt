#include "TestSubscribeWidget.h"

#include <QTreeWidget>
#include <QtTest/QtTest>
#include <QUuid>

#include "domain/MessageRecord.h"
#include "ui/SubscribeWidget.h"

TestSubscribeWidget::TestSubscribeWidget()
{
}

void TestSubscribeWidget::testTopicCountsSurviveConnectionSwitch()
{
    SubscribeWidget widget;
    widget.show();

    const QString connectionA = QStringLiteral("count-a-%1")
                                    .arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
    const QString connectionB = QStringLiteral("count-b-%1")
                                    .arg(QUuid::createUuid().toString(QUuid::WithoutBraces));

    widget.setConnectionName(connectionA);
    widget.resetSubscriptions({QStringLiteral("sensor/a")});
    widget.sltAddMessage(MessageRecord(
        connectionA,
        QStringLiteral("sensor/a"),
        MessageRecord::Direction::Received,
        QByteArrayLiteral("payload-a")
    ));
    QTest::qWait(120);

    auto *topicList = widget.findChild<QTreeWidget *>();
    QVERIFY(topicList != nullptr);
    QCOMPARE(topicList->topLevelItemCount(), 1);
    QCOMPARE(topicList->topLevelItem(0)->text(1), QStringLiteral("1"));

    widget.setConnectionName(connectionB);
    widget.resetSubscriptions({QStringLiteral("sensor/b")});
    widget.sltAddMessage(MessageRecord(
        connectionB,
        QStringLiteral("sensor/b"),
        MessageRecord::Direction::Received,
        QByteArrayLiteral("payload-b")
    ));
    QTest::qWait(120);
    QCOMPARE(topicList->topLevelItemCount(), 1);
    QCOMPARE(topicList->topLevelItem(0)->text(1), QStringLiteral("1"));

    widget.setConnectionName(connectionA);
    QTest::qWait(120);
    QCOMPARE(topicList->topLevelItemCount(), 1);
    QCOMPARE(topicList->topLevelItem(0)->data(0, Qt::UserRole).toString(), QStringLiteral("sensor/a"));
    QCOMPARE(topicList->topLevelItem(0)->text(1), QStringLiteral("1"));
}
