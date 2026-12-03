// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "clockcontroller.h"

#include "wordclock.h"

namespace {
constexpr int SafetyMarginMs = 50;   // nicht exakt auf der Minutengrenze aufwachen
}

ClockController::ClockController(std::unique_ptr<TimeSource> timeSource, QObject *parent)
    : QObject(parent)
    , m_timeSource(std::move(timeSource))
    , m_clock(std::make_unique<WordClock>())
{
    Q_ASSERT(m_timeSource);

    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::CoarseTimer);
    connect(&m_timer, &QTimer::timeout, this, &ClockController::onTimeout);
}

ClockController::~ClockController() = default;   // hier ist WordClock vollstaendig bekannt

const WordClock &ClockController::clock() const
{
    return *m_clock;
}

QString ClockController::sentence() const
{
    return m_clock->sentence(m_timeSource->currentTime()).join(QLatin1Char(' '));
}

int ClockController::msecsToNextMinute(const QTime &time)
{
    const int msInMinute = time.second() * 1000 + time.msec();
    return 60000 - msInMinute + SafetyMarginMs;
}

void ClockController::start()
{
    update();
    scheduleNextUpdate();
}

void ClockController::stop()
{
    m_timer.stop();
}

void ClockController::update()
{
    const QList<int> cells = m_clock->litCells(m_timeSource->currentTime());
    if (cells == m_litCells)
        return;

    m_litCells = cells;
    Q_EMIT litCellsChanged(m_litCells);
}

void ClockController::onTimeout()
{
    update();
    scheduleNextUpdate();
}

void ClockController::scheduleNextUpdate()
{
    m_timer.start(msecsToNextMinute(m_timeSource->currentTime()));
}
