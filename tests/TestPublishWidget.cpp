#include "TestPublishWidget.h"

#include <QApplication>
#include <QDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>
#include <QUuid>
#include <QtTest/QtTest>

#include "ui/PublishWidget.h"

TestPublishWidget::TestPublishWidget()
{
}

void TestPublishWidget::testTimedPublishEmitsSignals()
{
    PublishWidget widget;
    widget.sltUpdateConnectionTargets({QStringLiteral("连接A")}, QStringLiteral("连接A"));
    QSignalSpy spy(&widget, &PublishWidget::sigPublishRequested);

    auto *topicInput = widget.findChild<QLineEdit *>(QStringLiteral("topicInput"));
    auto *payloadEditor = widget.findChild<QPlainTextEdit *>(QStringLiteral("payloadEditor"));
    auto *intervalSpin = widget.findChild<QSpinBox *>(QStringLiteral("timedIntervalSpinBox"));
    auto *timedButton = widget.findChild<QPushButton *>(QStringLiteral("timedPublishButton"));

    QVERIFY(topicInput != nullptr);
    QVERIFY(payloadEditor != nullptr);
    QVERIFY(intervalSpin != nullptr);
    QVERIFY(timedButton != nullptr);

    topicInput->setText(QStringLiteral("sensor/test"));
    payloadEditor->setPlainText(QStringLiteral("payload"));
    intervalSpin->setValue(100);

    timedButton->click();
    QTest::qWait(250);
    widget.sltStopTimedPublishing();

    QVERIFY(spy.count() >= 2);
}

void TestPublishWidget::testTimedPublishLocksTargets()
{
    PublishWidget widget;
    widget.sltUpdateConnectionTargets({QStringLiteral("连接A")}, QStringLiteral("连接A"));
    auto *topic = widget.findChild<QLineEdit *>(QStringLiteral("topicInput"));
    auto *payload = widget.findChild<QPlainTextEdit *>(QStringLiteral("payloadEditor"));
    QVERIFY(topic && payload);
    topic->setText(QStringLiteral("a/topic"));
    payload->setPlainText(QStringLiteral("payload-a"));
    widget.sltUpdateConnectionTargets({QStringLiteral("连接B")}, QStringLiteral("连接B"));
    topic->setText(QStringLiteral("b/topic"));
    payload->setPlainText(QStringLiteral("payload-b"));
    widget.sltUpdateConnectionTargets({QStringLiteral("连接A")}, QStringLiteral("连接A"));
    QCOMPARE(topic->text(), QStringLiteral("a/topic"));
    QCOMPARE(payload->toPlainText(), QStringLiteral("payload-a"));
    widget.sltUpdateConnectionTargets({QStringLiteral("连接B")}, QStringLiteral("连接B"));
    QCOMPARE(topic->text(), QStringLiteral("b/topic"));
    QCOMPARE(payload->toPlainText(), QStringLiteral("payload-b"));
}

void TestPublishWidget::testTimedPublishContinuesAfterConnectionSwitch()
{
    PublishWidget widget;
    const QString connectionA = QStringLiteral("timer-a-%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
    const QString connectionB = QStringLiteral("timer-b-%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
    widget.sltUpdateConnectionTargets({connectionA, connectionB}, connectionA);

    auto *topic = widget.findChild<QLineEdit *>(QStringLiteral("topicInput"));
    auto *payload = widget.findChild<QPlainTextEdit *>(QStringLiteral("payloadEditor"));
    auto *intervalSpin = widget.findChild<QSpinBox *>(QStringLiteral("timedIntervalSpinBox"));
    auto *timedButton = widget.findChild<QPushButton *>(QStringLiteral("timedPublishButton"));
    QVERIFY(topic && payload && intervalSpin && timedButton);

    topic->setText(QStringLiteral("a/timed"));
    payload->setPlainText(QStringLiteral("payload-a"));
    intervalSpin->setValue(50);

    QSignalSpy spy(&widget, &PublishWidget::sigPublishRequested);
    timedButton->click();
    QTRY_VERIFY(spy.count() >= 1);
    const int beforeSwitchCount = spy.count();

    widget.sltUpdateConnectionTargets({connectionA, connectionB}, connectionB);
    QVERIFY(!timedButton->isChecked());
    QTRY_VERIFY(spy.count() > beforeSwitchCount);

    const auto args = spy.takeLast();
    QCOMPARE(args.at(0).toStringList(), QStringList{connectionA});
    QCOMPARE(args.at(1).toString(), QStringLiteral("a/timed"));
    QCOMPARE(args.at(2).toByteArray(), QByteArray("payload-a"));

    widget.sltUpdateConnectionTargets({connectionA, connectionB}, connectionA);
    QVERIFY(timedButton->isChecked());

    widget.sltStopTimedPublishing();
}

void TestPublishWidget::testMultipleConnectionsKeepIndependentTimedPublish()
{
    PublishWidget widget;
    const QString connectionA = QStringLiteral("multi-a-%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
    const QString connectionB = QStringLiteral("multi-b-%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
    widget.sltUpdateConnectionTargets({connectionA, connectionB}, connectionA);

    auto *topic = widget.findChild<QLineEdit *>(QStringLiteral("topicInput"));
    auto *payload = widget.findChild<QPlainTextEdit *>(QStringLiteral("payloadEditor"));
    auto *intervalSpin = widget.findChild<QSpinBox *>(QStringLiteral("timedIntervalSpinBox"));
    auto *timedButton = widget.findChild<QPushButton *>(QStringLiteral("timedPublishButton"));
    QVERIFY(topic && payload && intervalSpin && timedButton);

    intervalSpin->setValue(50);
    topic->setText(QStringLiteral("a/timed"));
    payload->setPlainText(QStringLiteral("payload-a"));
    timedButton->click();
    QVERIFY(timedButton->isChecked());

    widget.sltUpdateConnectionTargets({connectionA, connectionB}, connectionB);
    QVERIFY(!timedButton->isChecked());
    intervalSpin->setValue(50);
    topic->setText(QStringLiteral("b/timed"));
    payload->setPlainText(QStringLiteral("payload-b"));
    timedButton->click();
    QVERIFY(timedButton->isChecked());

    QSignalSpy spy(&widget, &PublishWidget::sigPublishRequested);
    QTRY_VERIFY_WITH_TIMEOUT(spy.count() >= 4, 500);

    bool sawA = false;
    bool sawB = false;
    for (const auto &args : spy)
    {
        const QStringList targets = args.at(0).toStringList();
        if (targets == QStringList{connectionA}) sawA = true;
        if (targets == QStringList{connectionB}) sawB = true;
    }
    QVERIFY(sawA);
    QVERIFY(sawB);

    widget.sltUpdateConnectionTargets({connectionA, connectionB}, connectionA);
    QVERIFY(timedButton->isChecked());
    QCOMPARE(timedButton->text(), QStringLiteral("停止定时"));

    widget.sltStopTimedPublishing();
    widget.sltUpdateConnectionTargets({connectionA, connectionB}, connectionB);
    widget.sltStopTimedPublishing();
}

void TestPublishWidget::testSaveTopicButtonAddsTemplate()
{
    PublishWidget widget;
    const QString connection = QStringLiteral("save-template-%1")
                                   .arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
    widget.sltUpdateConnectionTargets({connection}, connection);

    auto *topic = widget.findChild<QLineEdit *>(QStringLiteral("topicInput"));
    auto *payload = widget.findChild<QPlainTextEdit *>(QStringLiteral("payloadEditor"));
    auto *saveButton = widget.findChild<QPushButton *>(QStringLiteral("saveTopicButton"));
    auto *savedList = widget.findChild<QListWidget *>(QStringLiteral("savedTopicsList"));
    QVERIFY(topic && payload && saveButton && savedList);

    QCOMPARE(savedList->count(), 0);

    topic->setText(QStringLiteral("template/topic"));
    payload->setPlainText(QStringLiteral("template-payload"));
    QTimer::singleShot(0, []()
    {
        auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog != nullptr);
        auto *nameInput = dialog->findChild<QLineEdit *>(QStringLiteral("lineEdit"));
        QVERIFY(nameInput != nullptr);
        nameInput->setText(QStringLiteral("template/topic"));
        dialog->accept();
    });
    saveButton->click();

    QCOMPARE(savedList->count(), 1);
    QCOMPARE(savedList->item(0)->text(), QStringLiteral("template/topic"));
}




