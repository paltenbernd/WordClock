// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "wordclockmodel.h"

#include "clockcontroller.h"
#include "wordclock.h"

WordClockModel::WordClockModel(QObject *parent)
    : WordClockModel(std::make_unique<ClockController>(), parent)
{
}

WordClockModel::WordClockModel(std::unique_ptr<ClockController> controller, QObject *parent)
    : QObject(parent)
    , m_controller(std::move(controller))
    , m_litMask(WordClock::letters().size(), false)
{
    Q_ASSERT(m_controller);

    connect(m_controller.get(), &ClockController::litCellsChanged,
            this, &WordClockModel::onLitCellsChanged);
    m_controller->start();
}

WordClockModel::~WordClockModel() = default;

QString WordClockModel::letters() const
{
    return WordClock::letters();
}

int WordClockModel::columns() const
{
    return WordClock::Columns;
}

int WordClockModel::rows() const
{
    return WordClock::Rows;
}

QString WordClockModel::sentence() const
{
    return m_controller->sentence();
}

void WordClockModel::onLitCellsChanged(const QList<int> &cells)
{
    m_litMask.fill(false);
    for (int i : cells)
        if (i >= 0 && i < m_litMask.size())
            m_litMask[i] = true;

    Q_EMIT litMaskChanged();
}
