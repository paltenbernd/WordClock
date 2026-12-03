// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CLOCKCONTROLLER_H
#define CLOCKCONTROLLER_H

#include <QList>
#include <QObject>
#include <QString>
#include <QTime>
#include <QTimer>

#include <memory>

#include "timesource.h"

class WordClock;

/*
 * Steuert die Anzeige ohne GUI: fragt zu jedem Minutenwechsel die Uhrzeit ab
 * und meldet geaenderte Leuchtfelder per Signal. Die Zeitquelle ist
 * austauschbar, damit sich das Verhalten in Unit-Tests pruefen laesst.
 */
class ClockController : public QObject {
    Q_OBJECT

public:
    explicit ClockController(std::unique_ptr<TimeSource> timeSource = std::make_unique<SystemTimeSource>(),
                             QObject *parent = nullptr);
    ~ClockController() override;

    const WordClock &clock() const;
    QList<int> litCells() const { return m_litCells; }
    QString sentence() const;
    bool isRunning() const { return m_timer.isActive(); }

    // Millisekunden bis kurz nach dem naechsten Minutenwechsel
    static int msecsToNextMinute(const QTime &time);

public Q_SLOTS:
    void start();
    void stop();
    void update();      // Uhrzeit jetzt abfragen; meldet nur Aenderungen

Q_SIGNALS:
    void litCellsChanged(const QList<int> &cells);

private Q_SLOTS:
    void onTimeout();   // Minutenwechsel: anzeigen und naechsten Wecker stellen

private:
    void scheduleNextUpdate();

    std::unique_ptr<TimeSource> m_timeSource;
    std::unique_ptr<WordClock> m_clock;   // Besitz; Header kommt mit Vorwaertsdeklaration aus
    QTimer m_timer;
    QList<int> m_litCells;
};

#endif // CLOCKCONTROLLER_H
