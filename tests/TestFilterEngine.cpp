#include "TestFilterEngine.h"

#include <QtTest/QtTest>
#include <QDateTime>
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <functional>

#include "logging/MessageFilterEngine.h"
#include "ui/FilterWidget.h"

void TestFilterEngine::initTestCase()
{
}

void TestFilterEngine::testEmptyRule()
{
    MessageFilterEngine engine;

    QList<MessageRecord> records;
    records.append(MessageRecord("conn1", "test/a", MessageRecord::Direction::Received, "hello"));
    records.append(MessageRecord("conn2", "test/b", MessageRecord::Direction::Received, "world"));

    FilterRule rule;
    QList<MessageRecord> result = engine.filter(records, rule);

    QCOMPARE(result.size(), 2);
}

void TestFilterEngine::testTopicFilter()
{
    MessageFilterEngine engine;

    QList<MessageRecord> records;
    records.append(MessageRecord("conn1", "home/temp", MessageRecord::Direction::Received, "25.5"));
    records.append(MessageRecord("conn1", "home/humidity", MessageRecord::Direction::Received, "60"));

    FilterRule rule;
    rule.m_topicFilter = QStringLiteral("home/temp");
    rule.m_logicOp = FilterRule::LogicOp::And;

    QList<MessageRecord> result = engine.filter(records, rule);

    QCOMPARE(result.size(), 1);
    QCOMPARE(result[0].m_topic, QString("home/temp"));
}

void TestFilterEngine::testKeywordFilter()
{
    MessageFilterEngine engine;

    QList<MessageRecord> records;
    records.append(MessageRecord("conn1", "test/a", MessageRecord::Direction::Received, "temperature alarm"));
    records.append(MessageRecord("conn1", "test/b", MessageRecord::Direction::Received, "normal operation"));

    FilterRule rule;
    rule.m_keyword = QStringLiteral("alarm");

    QList<MessageRecord> result = engine.filter(records, rule);

    QCOMPARE(result.size(), 1);
    QVERIFY(result[0].m_displayText.contains("alarm"));
}

void TestFilterEngine::testConnectionFilter()
{
    MessageFilterEngine engine;

    QList<MessageRecord> records;
    records.append(MessageRecord("alpha", "test/a", MessageRecord::Direction::Received, "data1"));
    records.append(MessageRecord("beta", "test/b", MessageRecord::Direction::Received, "data2"));

    FilterRule rule;
    rule.m_connectionName = QStringLiteral("alpha");

    QList<MessageRecord> result = engine.filter(records, rule);

    QCOMPARE(result.size(), 1);
    QCOMPARE(result[0].m_connectionName, QString("alpha"));
}

void TestFilterEngine::testTimeRangeFilter()
{
    MessageFilterEngine engine;

    QList<MessageRecord> records;
    MessageRecord r1("conn1", "test/a", MessageRecord::Direction::Received, "early");
    r1.m_timestamp = QDateTime(QDate(2026, 1, 1), QTime(1, 0, 0));
    records.append(r1);

    MessageRecord r2("conn1", "test/b", MessageRecord::Direction::Received, "mid");
    r2.m_timestamp = QDateTime(QDate(2026, 1, 2), QTime(12, 0, 0));
    records.append(r2);

    MessageRecord r3("conn1", "test/c", MessageRecord::Direction::Received, "late");
    r3.m_timestamp = QDateTime(QDate(2026, 1, 3), QTime(23, 0, 0));
    records.append(r3);

    FilterRule rule;
    rule.m_fromTime = QDateTime(QDate(2026, 1, 2), QTime(0, 0, 0));
    rule.m_toTime = QDateTime(QDate(2026, 1, 2), QTime(23, 59, 59));

    QList<MessageRecord> result = engine.filter(records, rule);

    QCOMPARE(result.size(), 1);
    QCOMPARE(result[0].m_topic, QString("test/b"));
}

void TestFilterEngine::testAndCombination()
{
    MessageFilterEngine engine;

    QList<MessageRecord> records;
    MessageRecord r1("conn1", "home/temp", MessageRecord::Direction::Received, "alarm high");
    r1.m_timestamp = QDateTime(QDate(2026, 1, 2), QTime(10, 0, 0));
    records.append(r1);

    MessageRecord r2("conn2", "home/humidity", MessageRecord::Direction::Received, "alarm low");
    r2.m_timestamp = QDateTime(QDate(2026, 1, 2), QTime(11, 0, 0));
    records.append(r2);

    MessageRecord r3("conn1", "home/light", MessageRecord::Direction::Received, "normal");
    r3.m_timestamp = QDateTime(QDate(2026, 1, 2), QTime(12, 0, 0));
    records.append(r3);

    // AND：连接=conn1 且关键字=alarm。
    FilterRule rule;
    rule.m_connectionName = QStringLiteral("conn1");
    rule.m_keyword = QStringLiteral("alarm");
    rule.m_logicOp = FilterRule::LogicOp::And;

    QList<MessageRecord> result = engine.filter(records, rule);

    QCOMPARE(result.size(), 1);
    QCOMPARE(result[0].m_topic, QString("home/temp"));
}

void TestFilterEngine::testOrCombination()
{
    MessageFilterEngine engine;

    QList<MessageRecord> records;
    records.append(MessageRecord("conn1", "test/a", MessageRecord::Direction::Received, "hello"));
    records.append(MessageRecord("conn2", "test/b", MessageRecord::Direction::Received, "world"));

    // OR：连接=conn1 或关键字=world。
    FilterRule rule;
    rule.m_connectionName = QStringLiteral("conn1");
    rule.m_keyword = QStringLiteral("world");
    rule.m_logicOp = FilterRule::LogicOp::Or;

    QList<MessageRecord> result = engine.filter(records, rule);

    QCOMPARE(result.size(), 2);
}

void TestFilterEngine::testNoMatchReturnsEmpty()
{
    MessageFilterEngine engine;

    QList<MessageRecord> records;
    records.append(MessageRecord("conn1", "test/a", MessageRecord::Direction::Received, "hello"));

    FilterRule rule;
    rule.m_keyword = QStringLiteral("not-exists");

    QList<MessageRecord> result = engine.filter(records, rule);

    QCOMPARE(result.size(), 0);
}

void TestFilterEngine::testTopicWildcardSingle()
{
    MessageFilterEngine engine;

    QList<MessageRecord> records;
    records.append(MessageRecord("conn1", "home/room1/temp", MessageRecord::Direction::Received, "25"));
    records.append(MessageRecord("conn1", "home/room2/temp", MessageRecord::Direction::Received, "26"));
    records.append(MessageRecord("conn1", "home/room1/humidity", MessageRecord::Direction::Received, "60"));

    FilterRule rule;
    rule.m_topicFilter = QStringLiteral("home/+/temp");

    QList<MessageRecord> result = engine.filter(records, rule);

    QCOMPARE(result.size(), 2);
}

void TestFilterEngine::testTopicWildcardMulti()
{
    MessageFilterEngine engine;

    QList<MessageRecord> records;
    records.append(MessageRecord("conn1", "home/room1/temp", MessageRecord::Direction::Received, "25"));
    records.append(MessageRecord("conn1", "home/room2/humidity", MessageRecord::Direction::Received, "60"));
    records.append(MessageRecord("conn1", "office/light", MessageRecord::Direction::Received, "on"));

    FilterRule rule;
    rule.m_topicFilter = QStringLiteral("home/#");

    QList<MessageRecord> result = engine.filter(records, rule);

    QCOMPARE(result.size(), 2);
}

void TestFilterEngine::testLargeDataSet()
{
    MessageFilterEngine engine;

    QList<MessageRecord> records;
    for (int i = 0; i < 10000; ++i)
    {
        QString topic = QStringLiteral("test/topic_%1").arg(i % 100);
        QByteArray payload = QStringLiteral("payload_%1").arg(i).toUtf8();
        records.append(MessageRecord("conn1", topic, MessageRecord::Direction::Received, payload));
    }

    FilterRule rule;
    rule.m_keyword = QStringLiteral("payload_500");

    QBENCHMARK
    {
        QList<MessageRecord> result = engine.filter(records, rule);
    }

    // 验证正确性。
    rule.m_keyword = QStringLiteral("payload_9999");
    QList<MessageRecord> result = engine.filter(records, rule);
    QCOMPARE(result.size(), 1);
}

void TestFilterEngine::testDisabledControlsDoNotFilter()
{
    FilterWidget widget;
    widget.setConnectionNames({QStringLiteral("alpha"), QStringLiteral("beta")});

    auto verifyToggle = [&widget](const char *checkName, const char *editorName,
                                  const std::function<bool(const FilterRule &)> &isCleared)
    {
        auto *check = widget.findChild<QCheckBox *>(QString::fromLatin1(checkName));
        auto *lineEdit = widget.findChild<QLineEdit *>(QString::fromLatin1(editorName));
        QVERIFY(check);
        QVERIFY(lineEdit);
        int changes = 0;
        QObject::connect(&widget, &FilterWidget::sigFilterChanged, &widget,
                         [&changes](const FilterRule &) { ++changes; });
        check->setChecked(true);
        lineEdit->setText(QStringLiteral("home/#"));
        const int before = changes;
        check->setChecked(false);
        QVERIFY(changes > before);
        QVERIFY(isCleared(widget.currentRule()));
    };

    verifyToggle("enableTopicCheck", "filterTopicEdit",
                 [](const FilterRule &r) { return r.m_topicFilter.isEmpty(); });
    verifyToggle("enableKeywordCheck", "filterKeywordEdit",
                 [](const FilterRule &r) { return r.m_keyword.isEmpty(); });

    auto *connectionCheck = widget.findChild<QCheckBox *>(QStringLiteral("enableConnectionCheck"));
    auto *connectionCombo = widget.findChild<QComboBox *>(QStringLiteral("filterConnectionComboBox"));
    QVERIFY(connectionCheck);
    QVERIFY(connectionCombo);
    connectionCheck->setChecked(true);
    connectionCombo->setCurrentText(QStringLiteral("alpha"));
    connectionCheck->setChecked(false);
    QVERIFY(widget.currentRule().m_connectionName.isEmpty());

    auto *timeCheck = widget.findChild<QCheckBox *>(QStringLiteral("enableTimeRangeCheck"));
    QVERIFY(timeCheck);
    timeCheck->setChecked(true);
    timeCheck->setChecked(false);
    QVERIFY(!widget.currentRule().m_fromTime.isValid());
    QVERIFY(!widget.currentRule().m_toTime.isValid());
}



