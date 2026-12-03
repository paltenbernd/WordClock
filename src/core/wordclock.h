// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef WORDCLOCK_H
#define WORDCLOCK_H

#include <QList>
#include <QString>
#include <QStringList>
#include <QTime>

#include "digraph.h"

/*
 * Logik der Wortuhr ohne GUI: Buchstabenmatrix, Wortgraph und die
 * Zuordnung einer Uhrzeit zu den leuchtenden Feldern.
 */
class WordClock {
public:
    static constexpr int Columns = 11;
    static constexpr int Rows = 10;

    WordClock();

    // Die 110 Buchstaben der Matrix, zeilenweise.
    static const QString &letters();

    // Woerter des Satzes fuer die (auf 5 Minuten gerundete) Uhrzeit.
    QStringList sentence(const QTime &time) const;

    // Indizes (0..109) der Felder, die fuer die Uhrzeit leuchten.
    QList<int> litCells(const QTime &time) const;

private:
    digraph D;
};

#endif // WORDCLOCK_H
