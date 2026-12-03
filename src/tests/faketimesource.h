// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef FAKETIMESOURCE_H
#define FAKETIMESOURCE_H

#include "timesource.h"

// Zeitquelle mit fest vorgegebener, im Test aenderbarer Uhrzeit
class FakeTimeSource : public TimeSource {
public:
    explicit FakeTimeSource(const QTime &time) : m_time(time) {}

    QTime currentTime() const override { return m_time; }
    void setTime(const QTime &time) { m_time = time; }

private:
    QTime m_time;
};

#endif // FAKETIMESOURCE_H
