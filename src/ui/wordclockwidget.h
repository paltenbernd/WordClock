// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef WORDCLOCKWIDGET_H
#define WORDCLOCKWIDGET_H

#include <QColor>
#include <QList>
#include <QString>
#include <QWidget>

#include <vector>

/*
 * Zeichnet ein Buchstabenraster und hebt die leuchtenden Felder hervor.
 * Kennt keine Uhrzeit; welche Felder leuchten, bestimmt der Aufrufer.
 * Zellen- und Schriftgroesse ergeben sich bei jedem Zeichnen aus der
 * aktuellen Widgetgroesse.
 */
class WordClockWidget : public QWidget {
    Q_OBJECT

public:
    explicit WordClockWidget(QWidget *parent = nullptr);

    void setLetters(const QString &letters, int columns, int rows);
    QString letters() const { return m_letters; }
    int columns() const { return m_columns; }
    int rows() const { return m_rows; }

    QList<int> litCells() const;

    // Geometrie fuer die aktuelle Widgetgroesse
    QRectF cellRect(int index) const;
    int letterPixelSize() const;

    QColor onColor() const { return m_on; }
    QColor offColor() const { return m_off; }
    QColor backgroundColor() const { return m_background; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

public Q_SLOTS:
    void setLitCells(const QList<int> &cells);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    qreal cellSize() const;
    QPointF gridOrigin() const;

    QString m_letters;
    int m_columns = 0;
    int m_rows = 0;
    std::vector<bool> m_lit;

    QColor m_on {Qt::white};
    QColor m_off {0x1e, 0x2a, 0x55};
    QColor m_background {Qt::black};
};

#endif // WORDCLOCKWIDGET_H
