// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TIMESOURCE_H
#define TIMESOURCE_H

#include <QTime>

/*
 * Liefert die aktuelle Uhrzeit. Abstrahiert, damit Unit-Tests eine feste
 * Zeit vorgeben koennen.
 */
class TimeSource {
public:
    virtual ~TimeSource() = default;
    virtual QTime currentTime() const = 0;
};

// Systemuhr - im Programm verwendet
class SystemTimeSource : public TimeSource {
public:
    QTime currentTime() const override { return QTime::currentTime(); }
};

#endif // TIMESOURCE_H
