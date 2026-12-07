// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef WORDCLOCKMODEL_H
#define WORDCLOCKMODEL_H

#include <QList>
#include <QObject>
#include <QString>

#include <memory>

class ClockController;

/*
 * Stellt die Wortuhr fuer QML bereit (Plasma-Hintergrund, Sperrbildschirm).
 * Duenne Huelle um ClockController: Buchstaben, Rastergroesse und eine
 * Maske der leuchtenden Felder, die sich zum Minutenwechsel aktualisiert.
 *
 *   import de.h_da.wordclock
 *   WordClockModel { id: clock }      // clock.litMask[i] == true -> Feld i leuchtet
 */
class WordClockModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString letters READ letters CONSTANT)
    Q_PROPERTY(int columns READ columns CONSTANT)
    Q_PROPERTY(int rows READ rows CONSTANT)
    Q_PROPERTY(QList<bool> litMask READ litMask NOTIFY litMaskChanged)
    Q_PROPERTY(QString sentence READ sentence NOTIFY litMaskChanged)

public:
    explicit WordClockModel(QObject *parent = nullptr);
    explicit WordClockModel(std::unique_ptr<ClockController> controller, QObject *parent = nullptr);
    ~WordClockModel() override;

    QString letters() const;
    int columns() const;
    int rows() const;
    QList<bool> litMask() const { return m_litMask; }
    QString sentence() const;

Q_SIGNALS:
    void litMaskChanged();

private Q_SLOTS:
    void onLitCellsChanged(const QList<int> &cells);

private:
    std::unique_ptr<ClockController> m_controller;
    QList<bool> m_litMask;
};

#endif // WORDCLOCKMODEL_H
