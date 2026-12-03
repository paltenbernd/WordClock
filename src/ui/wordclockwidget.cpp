// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "wordclockwidget.h"

#include <QPainter>

#include <algorithm>

namespace {
constexpr qreal MarginFactor = 0.6;   // Rand um das Raster, in Zellen
constexpr qreal FontFactor = 0.55;    // Buchstabenhoehe relativ zur Zelle
}

WordClockWidget::WordClockWidget(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_OpaquePaintEvent);   // wir fuellen den Hintergrund selbst
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void WordClockWidget::setLetters(const QString &letters, int columns, int rows)
{
    Q_ASSERT(columns > 0 && rows > 0 && letters.size() == columns * rows);

    m_letters = letters;
    m_columns = columns;
    m_rows = rows;
    m_lit.assign(size_t(letters.size()), false);

    updateGeometry();
    update();
}

QList<int> WordClockWidget::litCells() const
{
    QList<int> cells;
    for (size_t i = 0; i < m_lit.size(); i++)
        if (m_lit[i])
            cells << int(i);
    return cells;
}

void WordClockWidget::setLitCells(const QList<int> &cells)
{
    std::fill(m_lit.begin(), m_lit.end(), false);
    for (int i : cells)
        if (i >= 0 && size_t(i) < m_lit.size())
            m_lit[size_t(i)] = true;
    update();
}

qreal WordClockWidget::cellSize() const
{
    if (m_columns == 0 || m_rows == 0)
        return 0;

    // Quadratische Zellen, Raster plus Rand muss in beide Richtungen passen
    const qreal byWidth = width() / (m_columns + 2 * MarginFactor);
    const qreal byHeight = height() / (m_rows + 2 * MarginFactor);
    return std::min(byWidth, byHeight);
}

QPointF WordClockWidget::gridOrigin() const
{
    const qreal cell = cellSize();
    return {(width() - m_columns * cell) / 2, (height() - m_rows * cell) / 2};
}

QRectF WordClockWidget::cellRect(int index) const
{
    const qreal cell = cellSize();
    const QPointF origin = gridOrigin();
    return {origin.x() + (index % m_columns) * cell,
            origin.y() + (index / m_columns) * cell,
            cell, cell};
}

int WordClockWidget::letterPixelSize() const
{
    return std::max(1, int(cellSize() * FontFactor));
}

QSize WordClockWidget::sizeHint() const
{
    return {700, 650};
}

QSize WordClockWidget::minimumSizeHint() const
{
    return {200, 180};
}

void WordClockWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), m_background);

    if (m_letters.isEmpty())
        return;

    p.setRenderHint(QPainter::TextAntialiasing);

    QFont f = font();
    f.setBold(true);
    f.setPixelSize(letterPixelSize());
    p.setFont(f);

    for (int i = 0; i < m_letters.size(); i++) {
        p.setPen(m_lit[size_t(i)] ? m_on : m_off);
        p.drawText(cellRect(i), Qt::AlignCenter, QString(m_letters.at(i)));
    }
}
