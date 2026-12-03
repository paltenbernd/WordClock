// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include <memory>

class ClockController;
class WordClockWidget;
class QAction;
class QMenu;

/*
 * Hauptfenster: zeigt das WordClockWidget und bietet Menue, Kontextmenue,
 * Vollbild und Info-Dialog. Die Zeitsteuerung uebernimmt der uebergebene
 * ClockController, das Fenster besitzt ihn.
 *
 * Besitzverhaeltnisse:
 *  - m_controller: std::unique_ptr (kein Qt-Elternobjekt)
 *  - Widgets, Menues, Aktionen: Qt-Elternobjekt (this); die Zeiger hier
 *    sind nur beobachtend und werden nie selbst geloescht.
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(std::unique_ptr<ClockController> controller, QWidget *parent = nullptr);
    ~MainWindow() override;

    WordClockWidget *clockWidget() const { return m_clockWidget; }
    ClockController *controller() const { return m_controller.get(); }
    QAction *fullScreenAction() const { return m_fullScreenAction; }
    QAction *quitAction() const { return m_quitAction; }
    QAction *aboutAction() const { return m_aboutAction; }

public Q_SLOTS:
    void bringToFront();      // vorhandenes Fenster nach vorn holen (Einzelinstanz)
    void setFullScreen(bool on);
    void about();

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void createActions();
    void createMenus();
    void retranslateUi();

    std::unique_ptr<ClockController> m_controller;

    WordClockWidget *m_clockWidget = nullptr;
    QMenu *m_fileMenu = nullptr;
    QMenu *m_helpMenu = nullptr;
    QAction *m_fullScreenAction = nullptr;
    QAction *m_quitAction = nullptr;
    QAction *m_aboutAction = nullptr;
};

#endif // MAINWINDOW_H
