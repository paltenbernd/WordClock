// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "wordclock.h"

namespace {

constexpr int NoNodes = 22;

// Erstes Feld der Stundenzeilen (Zeile 4). Stundenwoerter werden erst ab hier
// gesucht, damit z. B. "FUENF UHR" nicht das Minuten-FUENF in Zeile 0 trifft.
constexpr int FirstHourCell = 4 * WordClock::Columns;

} // namespace

const QString &WordClock::letters()
{
    static const QString L = QStringLiteral(
        "ESKISTAFÜNF"
        "ZEHNZWANZIG"
        "DREIVIERTEL"
        "VORFUNKNACH"
        "HALBAELFÜNF"
        "EINSXAMZWEI"
        "DREIPMJVIER"
        "SECHSNLACHT"
        "SIEBENZWÖLF"
        "ZEHNEUNKUHR");
    Q_ASSERT(L.size() == Columns * Rows);
    return L;
}

WordClock::WordClock()
{
    const std::string N[NoNodes] = {
        "IST", "FÜNF", "ZEHN", "VIERTEL", "ZWANZIG", "VOR", "NACH", "HALB", "", "",
        "EINS", "ZWEI", "DREI", "VIER", "FÜNF", "SECHS",
        "SIEBEN", "ACHT", "NEUN", "ZEHN", "ELF", "ZWÖLF"};

    // Knoten
    for (int i = 0; i < NoNodes; i++)
        D.addWord(i, N[i]);

    // Kanten: Minuten
    D.addConnection(N_IST, N_NACH_h, 0);

    D.addConnection(N_IST, N_5, 5);
    D.addConnection(N_5, N_NACH, 5);
    D.addConnection(N_NACH, N_NACH_h, 5);

    D.addConnection(N_IST, N_10, 10);
    D.addConnection(N_10, N_NACH, 10);
    D.addConnection(N_NACH, N_NACH_h, 10);

    D.addConnection(N_IST, N_VIERTEL, 15);
    D.addConnection(N_VIERTEL, N_NACH, 15);
    D.addConnection(N_NACH, N_NACH_h, 15);

    D.addConnection(N_IST, N_20, 20);
    D.addConnection(N_20, N_NACH, 20);
    D.addConnection(N_NACH, N_NACH_h, 20);

    D.addConnection(N_IST, N_5, 25);
    D.addConnection(N_5, N_VOR, 25);
    D.addConnection(N_VOR, N_HALB, 25);
    D.addConnection(N_HALB, N_VOR_h, 25);

    D.addConnection(N_IST, N_HALB, 30);
    D.addConnection(N_HALB, N_VOR_h, 30);

    D.addConnection(N_IST, N_5, 35);
    D.addConnection(N_5, N_NACH, 35);
    D.addConnection(N_NACH, N_HALB, 35);
    D.addConnection(N_HALB, N_VOR_h, 35);

    D.addConnection(N_IST, N_20, 40);
    D.addConnection(N_20, N_VOR, 40);
    D.addConnection(N_VOR, N_VOR_h, 40);

    D.addConnection(N_IST, N_VIERTEL, 45);
    D.addConnection(N_VIERTEL, N_VOR, 45);
    D.addConnection(N_VOR, N_VOR_h, 45);

    D.addConnection(N_IST, N_10, 50);
    D.addConnection(N_10, N_VOR, 50);
    D.addConnection(N_VOR, N_VOR_h, 50);

    D.addConnection(N_IST, N_5, 55);
    D.addConnection(N_5, N_VOR, 55);
    D.addConnection(N_VOR, N_VOR_h, 55);

    // Kanten: Stunden
    const int hourNode[12] = {N_U12, N_U1, N_U2, N_U3, N_U4, N_U5,
                              N_U6, N_U7, N_U8, N_U9, N_U10, N_U11};
    for (int h = 0; h < 12; h++) {
        D.addConnection(N_NACH_h, hourNode[h], h);                 // "... NACH h"
        D.addConnection(N_VOR_h, hourNode[(h + 1) % 12], h);       // "... VOR h+1"
    }
}

QStringList WordClock::sentence(const QTime &time) const
{
    // Auf 5 Minuten runden (ab x:x3 aufrunden); ueber 60 Minuten hinaus
    // wird die Stunde weitergezaehlt.
    int total = time.hour() * 60 + time.minute();
    total = ((total + 2) / 5) * 5;

    const int h = (total / 60) % 12;
    const int min = total % 60;

    QStringList words;
    for (const std::string &w : D.GetSentence(h, min))
        words << QString::fromStdString(w);
    return words;
}

QList<int> WordClock::litCells(const QTime &time) const
{
    const QString &M = letters();
    const QStringList words = sentence(time);

    // Das Stundenwort ist das letzte Wort bzw. das vorletzte vor "UHR".
    const int hourIndex = words.size() - (words.endsWith(QStringLiteral("UHR")) ? 2 : 1);

    QList<int> cells;
    int pos = 0; // Suchposition: hinter dem zuletzt gefundenen Wort

    for (int i = 0; i < words.size(); i++) {
        if (i == hourIndex)
            pos = qMax(pos, FirstHourCell);

        const int found = M.indexOf(words[i], pos);
        if (found < 0)
            continue;

        for (int c = found; c < found + words[i].size(); c++)
            cells << c;

        pos = found + words[i].size();
    }

    return cells;
}
