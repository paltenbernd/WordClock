// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QAction>
#include <QApplication>
#include <QImage>
#include <QMenuBar>
#include <QPointer>
#include <QSignalSpy>
#include <QTest>
#include <QTimer>

#include <cmath>
#include <memory>

#include "clockcontroller.h"
#include "faketimesource.h"
#include "mainwindow.h"
#include "wordclock.h"
#include "wordclockwidget.h"

namespace {

std::unique_ptr<ClockController> fixedClock(QTime t)
{
    return std::make_unique<ClockController>(std::make_unique<FakeTimeSource>(t));
}

// Erwartete Buchstabengroesse, unabhaengig von der Implementierung berechnet
int expectedPixelSize(QSize s)
{
    const double cell = std::min(s.width() / (11 + 1.2), s.height() / (10 + 1.2));
    return std::max(1, int(cell * 0.55));
}

bool containsColor(const QImage &img, const QRect &r, const QColor &c, int tolerance = 40)
{
    for (int y = r.top(); y <= r.bottom(); y++)
        for (int x = r.left(); x <= r.right(); x++) {
            const QColor p = img.pixelColor(x, y);
            if (std::abs(p.red() - c.red()) < tolerance && std::abs(p.green() - c.green()) < tolerance
                && std::abs(p.blue() - c.blue()) < tolerance)
                return true;
        }
    return false;
}

} // namespace

// Beendet die Ereignisschleife mit Code 99, falls das Schliessen sie nicht beendet.
// (Eigene Klasse, weil private Slots der Testklasse als Testfaelle laufen wuerden.)
class Watchdog : public QObject {
    Q_OBJECT

public:
    Watchdog()
    {
        m_timer.setSingleShot(true);
        connect(&m_timer, &QTimer::timeout, this, &Watchdog::onTimeout);
    }
    void start(int ms) { m_timer.start(ms); }
    void stop() { m_timer.stop(); }

private Q_SLOTS:
    void onTimeout() { QCoreApplication::exit(99); }

private:
    QTimer m_timer;
};

class TestUi : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void init();
    void cleanup();

    // WordClockWidget
    void fontSizeFollowsWidgetSizeWithoutShowing();
    void paintsLitAndUnlitCells();
    void ignoresInvalidCells();

    // MainWindow
    void fontIsCorrectRightAfterStart();
    void showsTimeOfController();
    void ownsController();
    void closingWindowQuitsApplication();
    void quitActionClosesWindow();
    void bringToFrontOpensNoSecondWindow();
    void fullScreenHidesMenuBar();

private:
    QPointer<MainWindow> m_window;
};

void TestUi::init()
{
    m_window = new MainWindow(fixedClock(QTime(19, 25)));
}

void TestUi::cleanup()
{
    delete m_window;
}

// Regression: Schriftgroesse darf nicht erst nach einer Groessenaenderung stimmen
void TestUi::fontSizeFollowsWidgetSizeWithoutShowing()
{
    WordClockWidget w;
    w.setLetters(WordClock::letters(), WordClock::Columns, WordClock::Rows);

    w.resize(550, 500);
    QCOMPARE(w.letterPixelSize(), expectedPixelSize({550, 500}));

    w.resize(1100, 1000);
    QCOMPARE(w.letterPixelSize(), expectedPixelSize({1100, 1000}));
}

void TestUi::paintsLitAndUnlitCells()
{
    WordClockWidget w;
    w.setLetters(WordClock::letters(), WordClock::Columns, WordClock::Rows);
    w.resize(440, 400);
    w.setLitCells({0});                     // "E" leuchtet, "K" (Index 2) nicht

    const QImage img = w.grab().toImage();
    const QRect lit = w.cellRect(0).toAlignedRect();
    const QRect unlit = w.cellRect(2).toAlignedRect();

    QVERIFY(containsColor(img, lit, w.onColor()));
    QVERIFY(!containsColor(img, unlit, w.onColor()));
    QVERIFY(containsColor(img, unlit, w.offColor()));
}

void TestUi::ignoresInvalidCells()
{
    WordClockWidget w;
    w.setLetters(WordClock::letters(), WordClock::Columns, WordClock::Rows);
    w.setLitCells({-1, 3, 110, 5000});
    QCOMPARE(w.litCells(), QList<int>({3}));
}

void TestUi::fontIsCorrectRightAfterStart()
{
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window));

    WordClockWidget *w = m_window->clockWidget();
    QCOMPARE(w->letterPixelSize(), expectedPixelSize(w->size()));
    QVERIFY2(w->letterPixelSize() >= 25, qPrintable(QString::number(w->letterPixelSize())));
}

void TestUi::showsTimeOfController()
{
    const WordClock logic;
    QCOMPARE(m_window->clockWidget()->litCells(), logic.litCells(QTime(19, 25)));
}

void TestUi::ownsController()
{
    QSignalSpy destroyed(m_window->controller(), &QObject::destroyed);
    delete m_window;
    QCOMPARE(destroyed.count(), 1);
}

void TestUi::closingWindowQuitsApplication()
{
    QVERIFY(QApplication::quitOnLastWindowClosed());
    QSignalSpy lastClosed(qApp, &QGuiApplication::lastWindowClosed);

    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window));

    // Echte Ereignisschleife: Schliessen des Fensters muss exec() beenden
    Watchdog watchdog;
    watchdog.start(3000);
    QTimer::singleShot(100, m_window, &QWidget::close);

    const int rc = QApplication::exec();
    watchdog.stop();

    QCOMPARE(rc, 0);                    // 99 hiesse: Anwendung lief weiter
    QCOMPARE(lastClosed.count(), 1);
}

void TestUi::quitActionClosesWindow()
{
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window));
    m_window->quitAction()->trigger();
    QVERIFY(!m_window->isVisible());
}

void TestUi::bringToFrontOpensNoSecondWindow()
{
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window));
    m_window->showMinimized();

    m_window->bringToFront();
    m_window->bringToFront();

    int visibleTopLevels = 0;
    for (QWidget *w : QApplication::topLevelWidgets())
        if (w->isVisible())
            visibleTopLevels++;
    QCOMPARE(visibleTopLevels, 1);
    QVERIFY(!m_window->isMinimized());
}

void TestUi::fullScreenHidesMenuBar()
{
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window));

    m_window->fullScreenAction()->trigger();
    QTRY_VERIFY(m_window->isFullScreen());
    QVERIFY(!m_window->menuBar()->isVisible());
    QVERIFY(m_window->fullScreenAction()->isChecked());

    m_window->fullScreenAction()->trigger();
    QTRY_VERIFY(!m_window->isFullScreen());
    QVERIFY(m_window->menuBar()->isVisible());
    QVERIFY(!m_window->fullScreenAction()->isChecked());
}

int main(int argc, char *argv[])
{
    // Ohne Display lauffaehig (Build-Server, make check)
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QApplication app(argc, argv);
    QApplication::setQuitOnLastWindowClosed(true);
    TestUi test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_ui.moc"
