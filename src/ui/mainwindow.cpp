// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "mainwindow.h"

#include "clockcontroller.h"
#include "wordclock.h"
#include "wordclockwidget.h"

#include <QAction>
#include <QApplication>
#include <QContextMenuEvent>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>

MainWindow::MainWindow(std::unique_ptr<ClockController> controller, QWidget *parent)
    : QMainWindow(parent)
    , m_controller(std::move(controller))
{
    Q_ASSERT(m_controller);

    m_clockWidget = new WordClockWidget(this);
    m_clockWidget->setLetters(WordClock::letters(), WordClock::Columns, WordClock::Rows);
    setCentralWidget(m_clockWidget);

    createActions();
    createMenus();
    retranslateUi();

    resize(750, 750);

    connect(m_controller.get(), &ClockController::litCellsChanged,
            m_clockWidget, &WordClockWidget::setLitCells);
    m_controller->start();
}

MainWindow::~MainWindow() = default;   // ClockController hier vollstaendig bekannt

void MainWindow::createActions()
{
    m_fullScreenAction = new QAction(this);
    m_fullScreenAction->setShortcut(QKeySequence::FullScreen);
    m_fullScreenAction->setCheckable(true);
    connect(m_fullScreenAction, &QAction::toggled, this, &MainWindow::setFullScreen);
#ifndef Q_OS_WASM
    addAction(m_fullScreenAction);   // Kuerzel auch bei ausgeblendeter Menueleiste
#endif

    m_quitAction = new QAction(this);
    m_quitAction->setShortcut(QKeySequence::Quit);
    m_quitAction->setMenuRole(QAction::QuitRole);
    connect(m_quitAction, &QAction::triggered, this, &QWidget::close);
#ifndef Q_OS_WASM
    addAction(m_quitAction);
#endif

    m_aboutAction = new QAction(this);
    m_aboutAction->setMenuRole(QAction::AboutRole);
    connect(m_aboutAction, &QAction::triggered, this, &MainWindow::about);
}

void MainWindow::createMenus()
{
    m_fileMenu = menuBar()->addMenu(QString());
    m_fileMenu->addAction(m_fullScreenAction);
    m_fileMenu->addSeparator();
    m_fileMenu->addAction(m_quitAction);

    m_helpMenu = menuBar()->addMenu(QString());
    m_helpMenu->addAction(m_aboutAction);
}

void MainWindow::retranslateUi()
{
    m_fileMenu->setTitle(tr("&File"));
    m_helpMenu->setTitle(tr("&Help"));
    m_fullScreenAction->setText(tr("&Full Screen"));
    m_quitAction->setText(tr("&Quit"));
    m_aboutAction->setText(tr("&About Word Clock"));
}

void MainWindow::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::LanguageChange)
        retranslateUi();
    else if (event->type() == QEvent::WindowStateChange) {
        // Zustand kann auch der Fenstermanager aendern: Menue und Haken nachziehen
        menuBar()->setVisible(!isFullScreen());
        m_fullScreenAction->setChecked(isFullScreen());
    }

    QMainWindow::changeEvent(event);
}

void MainWindow::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);
#ifdef Q_OS_WASM
    menu.addAction(m_aboutAction);          // im Browser: kein Vollbild/Beenden
#else
    menu.addAction(m_fullScreenAction);
    menu.addAction(m_aboutAction);
    menu.addSeparator();
    menu.addAction(m_quitAction);
#endif
    menu.exec(event->globalPos());
}

void MainWindow::setFullScreen(bool on)
{
    if (on == isFullScreen())
        return;

    // Menueleiste und Haken folgen in changeEvent() dem tatsaechlichen Zustand
    if (on)
        showFullScreen();
    else
        showNormal();
}

void MainWindow::bringToFront()
{
    if (isMinimized())
        showNormal();
    show();
    raise();
    activateWindow();
}

void MainWindow::about()
{
    QMessageBox::about(this, tr("About Word Clock"),
        tr("<h3>Word Clock %1</h3>"
           "<p>Shows the current time in German words.</p>"
           "<p>Copyright &copy; 2019&ndash;2026 Peter Altenbernd<br>"
           "<a href=\"mailto:peter.altenbernd@h-da.de\">peter.altenbernd@h-da.de</a></p>"
           "<p>This program is free software, licensed under the "
           "GNU General Public License, version 3 or later.</p>")
            .arg(QApplication::applicationVersion()));
}
