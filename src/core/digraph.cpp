// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "digraph.h"

#include <cassert>

void digraph::addWord(int v, const std::string &s)
{
    assert(size == v);
    assert(v < MaxNode);

    V[v] = s;
    size++;
}

void digraph::addConnection(int v, int w, int m)
{
    assert(v >= 0 && v < size);
    assert(w >= 0 && w < size);

    E[v][w].push_back(m);
}

/*
 * Folgt ab "IST" den Kanten mit Markierung min bis zu einem der Hilfsknoten
 * VOR_h/NACH_h und von dort der Kante mit Markierung h zum Stundenwort.
 */
std::vector<std::string> digraph::GetSentence(int h, int min) const
{
    std::vector<std::string> R;

    R.push_back("ES");          // Sonderbehandlung: "ES" steht immer am Anfang
    R.push_back(V[N_IST]);

    // Minuten
    int v = N_IST;

    while (v != N_VOR_h && v != N_NACH_h) {
        int next = -1;

        for (int w = 0; w < size && next < 0; w++)
            for (int e : E[v][w])
                if (e == min) {
                    next = w;
                    break;
                }

        if (next < 0) {          // kein passender Pfad
            R.push_back("ERROR");
            return R;
        }

        v = next;

        if (v != N_VOR_h && v != N_NACH_h)
            R.push_back(V[v]);
    }

    // Stunden
    for (int w = 0; w < size; w++)
        for (int e : E[v][w])
            if (e == h) {
                if (min == 0) {
                    // Sonderbehandlung zur vollen Stunde: "EIN UHR" statt "EINS UHR", dann "UHR"
                    R.push_back(w == N_U1 ? "EIN" : V[w]);
                    R.push_back("UHR");
                } else {
                    R.push_back(V[w]);   // "FUENF NACH EINS", "HALB EINS" bleiben
                }

                return R;
            }

    R.push_back("ERROR");
    return R;
}
