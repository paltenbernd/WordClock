// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DIGRAPH_H
#define DIGRAPH_H

#include <array>
#include <list>
#include <string>
#include <vector>

/*
 * Gerichteter Graph, dessen Knoten Woerter sind. Die Kanten sind mit
 * Minuten- bzw. Stundenwerten markiert. Ein Pfad ab "IST" ergibt den
 * Satz fuer eine Uhrzeit.
 */

constexpr int MaxNode = 22;

enum {
    N_IST, N_5, N_10, N_VIERTEL, N_20, N_VOR, N_NACH, N_HALB, N_VOR_h, N_NACH_h,
    N_U1, N_U2, N_U3, N_U4, N_U5, N_U6, N_U7, N_U8, N_U9, N_U10, N_U11, N_U12
};

class digraph {
public:
    void addWord(int v, const std::string &s);     // fuege Wort s als Knoten v hinzu (v == Anzahl Knoten)
    void addConnection(int v, int w, int m);        // fuege Kante v -> w mit Markierung m hinzu
    int nodeCount() const { return size; }

    // Woerter fuer h (0..11) und min (0, 5, ..., 55); "ERROR" am Ende, wenn kein Pfad existiert.
    std::vector<std::string> GetSentence(int h, int min) const;

private:
    std::array<std::string, MaxNode> V;
    std::array<std::array<std::list<int>, MaxNode>, MaxNode> E;

    int size = 0; // Anzahl Knoten
};

#endif // DIGRAPH_H
