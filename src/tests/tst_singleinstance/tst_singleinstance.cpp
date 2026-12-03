// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QSignalSpy>
#include <QTest>
#include <QUuid>

#include <memory>

#include "singleinstance.h"

class TestSingleInstance : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void defaultKeyContainsAppId();
    void noRunningInstance();
    void secondStartActivatesFirst();
    void keyIsFreeAgainAfterFirstEnds();

private:
    static QString uniqueKey()
    {
        return QStringLiteral("wordclock-test-") + QUuid::createUuid().toString(QUuid::Id128);
    }
};

void TestSingleInstance::defaultKeyContainsAppId()
{
    QVERIFY(SingleInstance::defaultKey(QStringLiteral("de.h_da.WordClock"))
                .startsWith(QStringLiteral("de.h_da.WordClock-")));
}

void TestSingleInstance::noRunningInstance()
{
    SingleInstance first(uniqueKey());
    QVERIFY(!first.notifyRunningInstance(100));
    QVERIFY(!first.isListening());
}

void TestSingleInstance::secondStartActivatesFirst()
{
    const QString key = uniqueKey();

    SingleInstance first(key);
    QVERIFY(first.listen());
    QSignalSpy spy(&first, &SingleInstance::activationRequested);

    SingleInstance second(key);
    QVERIFY(second.notifyRunningInstance());
    QVERIFY(spy.wait(2000));
    QCOMPARE(spy.count(), 1);
}

void TestSingleInstance::keyIsFreeAgainAfterFirstEnds()
{
    const QString key = uniqueKey();

    auto first = std::make_unique<SingleInstance>(key);
    QVERIFY(first->listen());
    first.reset();                       // erste Instanz beendet

    SingleInstance next(key);
    QVERIFY(!next.notifyRunningInstance(100));
    QVERIFY(next.listen());
}

QTEST_GUILESS_MAIN(TestSingleInstance)
#include "tst_singleinstance.moc"
