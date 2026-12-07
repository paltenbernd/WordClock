// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QTest>

#include "digraph.h"
#include "wordclock.h"

class TestWordClock : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void letters();
    void sentence_data();
    void sentence();
    void allTimesLightExactlyTheSentence();
    void hourWordsLieInHourRows();
    void digraphUnknownMinuteGivesError();

private:
    WordClock clock;
};

static QString str(const char *utf8)
{
    return QString::fromUtf8(utf8);
}

void TestWordClock::letters()
{
    const QString &L = WordClock::letters();
    QCOMPARE(L.size(), WordClock::Columns * WordClock::Rows);
    QCOMPARE(L.left(WordClock::Columns), str("ESKISTAFÜNF"));
    QCOMPARE(L.right(WordClock::Columns), str("ZEHNEUNKUHR"));
}

void TestWordClock::sentence_data()
{
    QTest::addColumn<QTime>("time");
    QTest::addColumn<QString>("expected");

    // alle Minutenformen
    QTest::newRow("07:00") << QTime(7, 0)  << str("ES IST SIEBEN UHR");
    QTest::newRow("07:05") << QTime(7, 5)  << str("ES IST FÜNF NACH SIEBEN");
    QTest::newRow("07:10") << QTime(7, 10) << str("ES IST ZEHN NACH SIEBEN");
    QTest::newRow("07:15") << QTime(7, 15) << str("ES IST VIERTEL NACH SIEBEN");
    QTest::newRow("07:20") << QTime(7, 20) << str("ES IST ZWANZIG NACH SIEBEN");
    QTest::newRow("07:25") << QTime(7, 25) << str("ES IST FÜNF VOR HALB ACHT");
    QTest::newRow("07:30") << QTime(7, 30) << str("ES IST HALB ACHT");
    QTest::newRow("07:35") << QTime(7, 35) << str("ES IST FÜNF NACH HALB ACHT");
    QTest::newRow("07:40") << QTime(7, 40) << str("ES IST ZWANZIG VOR ACHT");
    QTest::newRow("07:45") << QTime(7, 45) << str("ES IST VIERTEL VOR ACHT");
    QTest::newRow("07:50") << QTime(7, 50) << str("ES IST ZEHN VOR ACHT");
    QTest::newRow("07:55") << QTime(7, 55) << str("ES IST FÜNF VOR ACHT");

    // 12-Stunden-Anzeige und Mitternacht
    QTest::newRow("00:00") << QTime(0, 0)   << str("ES IST ZWÖLF UHR");
    QTest::newRow("12:00") << QTime(12, 0)  << str("ES IST ZWÖLF UHR");
    QTest::newRow("13:00") << QTime(13, 0)  << str("ES IST EIN UHR");

    // "EIN UHR" nur zur vollen Stunde, sonst "EINS"
    QTest::newRow("01:00") << QTime(1, 0)   << str("ES IST EIN UHR");
    QTest::newRow("01:05") << QTime(1, 5)   << str("ES IST FÜNF NACH EINS");
    QTest::newRow("00:30") << QTime(0, 30)  << str("ES IST HALB EINS");
    QTest::newRow("00:55") << QTime(0, 55)  << str("ES IST FÜNF VOR EINS");
    QTest::newRow("round 00:58 to EIN UHR") << QTime(0, 58) << str("ES IST EIN UHR");
    QTest::newRow("round 13:02 down") << QTime(13, 2) << str("ES IST EIN UHR");
    QTest::newRow("23:45") << QTime(23, 45) << str("ES IST VIERTEL VOR ZWÖLF");
    QTest::newRow("11:30") << QTime(11, 30) << str("ES IST HALB ZWÖLF");
    QTest::newRow("00:25") << QTime(0, 25)  << str("ES IST FÜNF VOR HALB EINS");

    // Rundung auf 5 Minuten
    QTest::newRow("round 07:02 down") << QTime(7, 2)  << str("ES IST SIEBEN UHR");
    QTest::newRow("round 07:03 up")   << QTime(7, 3)  << str("ES IST FÜNF NACH SIEBEN");
    QTest::newRow("round 07:57 down") << QTime(7, 57) << str("ES IST FÜNF VOR ACHT");
    QTest::newRow("round 07:58 next hour") << QTime(7, 58) << str("ES IST ACHT UHR");
    QTest::newRow("round 11:58 to 12") << QTime(11, 58) << str("ES IST ZWÖLF UHR");
    QTest::newRow("round 23:59 to 0") << QTime(23, 59, 59) << str("ES IST ZWÖLF UHR");
}

void TestWordClock::sentence()
{
    QFETCH(QTime, time);
    QFETCH(QString, expected);
    QCOMPARE(clock.sentence(time).join(QLatin1Char(' ')), expected);
}

// Fuer alle 144 Zeiten: Leuchtfelder sind aufsteigend, eindeutig und
// ergeben hintereinander gelesen genau den Satz (ohne Leerzeichen).
void TestWordClock::allTimesLightExactlyTheSentence()
{
    const QString &L = WordClock::letters();

    for (int h = 0; h < 12; h++) {
        for (int m = 0; m < 60; m += 5) {
            const QTime t(h, m);
            const QStringList words = clock.sentence(t);
            QVERIFY2(!words.contains(QStringLiteral("ERROR")), qPrintable(t.toString()));

            const QList<int> cells = clock.litCells(t);
            QString lit;
            for (int i = 0; i < cells.size(); i++) {
                QVERIFY(cells[i] >= 0 && cells[i] < L.size());
                if (i > 0)
                    QVERIFY2(cells[i] > cells[i - 1], qPrintable(t.toString()));
                lit += L.at(cells[i]);
            }
            QCOMPARE(lit, words.join(QString()));
        }
    }
}

// Regression: "FUENF/ZEHN/DREI/VIER UHR" muessen das Stundenwort ab Zeile 4 treffen
void TestWordClock::hourWordsLieInHourRows()
{
    constexpr int firstHourCell = 4 * WordClock::Columns;

    for (int h = 0; h < 12; h++) {
        for (int m : {0, 5}) {
            const QTime t(h, m);
            const QStringList words = clock.sentence(t);
            const QString hourWord = words.at(words.size() - (m == 0 ? 2 : 1));
            const QList<int> cells = clock.litCells(t);
            const int hourStart = cells.size() - hourWord.size() - (m == 0 ? 3 : 0);
            QVERIFY2(cells.at(hourStart) >= firstHourCell,
                     qPrintable(t.toString() + QLatin1Char(' ') + hourWord));
        }
    }
}

void TestWordClock::digraphUnknownMinuteGivesError()
{
    digraph D;
    D.addWord(0, "IST");
    for (int i = 1; i < MaxNode; i++)
        D.addWord(i, "X");
    QCOMPARE(D.nodeCount(), MaxNode);

    const std::vector<std::string> s = D.GetSentence(3, 7);
    QCOMPARE(s.back(), std::string("ERROR"));
}

QTEST_GUILESS_MAIN(TestWordClock)
#include "tst_wordclock.moc"
