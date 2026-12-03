// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QSignalSpy>
#include <QTest>

#include <memory>

#include "clockcontroller.h"
#include "faketimesource.h"
#include "wordclock.h"

class TestClockController : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void msecsToNextMinute_data();
    void msecsToNextMinute();
    void updateEmitsOnlyOnChange();
    void startShowsTimeImmediately();
    void timerUpdatesAtMinuteChange();
    void sentenceUsesTimeSource();
};

void TestClockController::msecsToNextMinute_data()
{
    QTest::addColumn<QTime>("time");
    QTest::addColumn<int>("expected");

    QTest::newRow("full minute") << QTime(10, 0, 0, 0)   << 60050;
    QTest::newRow("half")        << QTime(10, 0, 30, 0)  << 30050;
    QTest::newRow("almost")      << QTime(10, 0, 59, 999) << 51;
}

void TestClockController::msecsToNextMinute()
{
    QFETCH(QTime, time);
    QFETCH(int, expected);
    QCOMPARE(ClockController::msecsToNextMinute(time), expected);
}

void TestClockController::updateEmitsOnlyOnChange()
{
    auto source = std::make_unique<FakeTimeSource>(QTime(12, 0));
    FakeTimeSource *time = source.get();          // beobachtend; Besitzer ist der Controller
    ClockController c(std::move(source));
    QSignalSpy spy(&c, &ClockController::litCellsChanged);

    c.update();
    QCOMPARE(spy.count(), 1);
    QCOMPARE(c.litCells(), c.clock().litCells(QTime(12, 0)));

    c.update();                 // gleiche Zeit
    QCOMPARE(spy.count(), 1);

    time->setTime(QTime(12, 2));// rundet weiterhin auf 12:00
    c.update();
    QCOMPARE(spy.count(), 1);

    time->setTime(QTime(12, 3));// rundet auf 12:05
    c.update();
    QCOMPARE(spy.count(), 2);
    QCOMPARE(spy.last().at(0).value<QList<int>>(), c.clock().litCells(QTime(12, 5)));
}

void TestClockController::startShowsTimeImmediately()
{
    ClockController c(std::make_unique<FakeTimeSource>(QTime(8, 30, 15)));
    QSignalSpy spy(&c, &ClockController::litCellsChanged);

    QVERIFY(!c.isRunning());
    c.start();
    QVERIFY(c.isRunning());
    QCOMPARE(spy.count(), 1);   // ohne auf den Timer zu warten
    QVERIFY(!c.litCells().isEmpty());

    c.stop();
    QVERIFY(!c.isRunning());
}

// Der Timer weckt kurz nach dem Minutenwechsel, aktualisiert und stellt sich neu
void TestClockController::timerUpdatesAtMinuteChange()
{
    auto source = std::make_unique<FakeTimeSource>(QTime(12, 2, 59, 950));   // 100 ms vor dem Wecken
    FakeTimeSource *time = source.get();
    ClockController c(std::move(source));
    QSignalSpy spy(&c, &ClockController::litCellsChanged);

    c.start();
    QCOMPARE(spy.count(), 1);

    time->setTime(QTime(12, 3));        // Minutenwechsel: rundet nun auf 12:05
    QVERIFY(spy.wait(2000));
    QCOMPARE(spy.count(), 2);
    QCOMPARE(c.litCells(), c.clock().litCells(QTime(12, 5)));
    QVERIFY(c.isRunning());             // naechster Wecker gestellt
}

void TestClockController::sentenceUsesTimeSource()
{
    ClockController c(std::make_unique<FakeTimeSource>(QTime(18, 45)));
    QCOMPARE(c.sentence(), QStringLiteral("ES IST VIERTEL VOR SIEBEN"));
}

QTEST_GUILESS_MAIN(TestClockController)
#include "tst_clockcontroller.moc"
