// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

#include "clockcontroller.h"
#include "faketimesource.h"
#include "wordclock.h"
#include "wordclockmodel.h"

namespace {

int whitePixels(const QImage &img)
{
    int n = 0;
    for (int y = 0; y < img.height(); y++)
        for (int x = 0; x < img.width(); x++) {
            const QColor c = img.pixelColor(x, y);
            if (c.red() > 230 && c.green() > 230 && c.blue() > 230)
                n++;
        }
    return n;
}

// Optional: Bilder zur Sichtpruefung ablegen (WC_SCREENSHOT_DIR=/pfad make check)
void saveScreenshot(const QImage &img, const char *name)
{
    const QString dir = qEnvironmentVariable("WC_SCREENSHOT_DIR");
    if (!dir.isEmpty())
        img.save(dir + QLatin1Char('/') + QLatin1String(name));
}

QList<int> trueIndices(const QList<bool> &mask)
{
    QList<int> r;
    for (int i = 0; i < mask.size(); i++)
        if (mask[i])
            r << i;
    return r;
}

} // namespace

class TestQml : public QObject {
    Q_OBJECT

private Q_SLOTS:
    // Modell (C++)
    void modelShowsTimeOfController();
    void modelUpdatesOnTimeChange();

    // QML-Modul wie Plasma es laedt
    void pluginLoadsInQml();
    void viewRendersLitLetters();

    // Plasma-Paket
    void plasmaMainQmlLoads();
    void plasmaMetadataIsValid();

private:
    static void setupEngine(QQmlEngine *engine)
    {
        engine->addImportPath(QStringLiteral(WC_QML_IMPORT_PATH));
        engine->addImportPath(QStringLiteral(WC_STUB_IMPORT_PATH));
    }
};

void TestQml::modelShowsTimeOfController()
{
    WordClockModel model(std::make_unique<ClockController>(
        std::make_unique<FakeTimeSource>(QTime(19, 25))));

    const WordClock logic;
    QCOMPARE(model.columns(), WordClock::Columns);
    QCOMPARE(model.rows(), WordClock::Rows);
    QCOMPARE(model.letters(), WordClock::letters());
    QCOMPARE(model.litMask().size(), WordClock::letters().size());
    QCOMPARE(trueIndices(model.litMask()), logic.litCells(QTime(19, 25)));
    QCOMPARE(model.sentence(), QString::fromUtf8("ES IST FÜNF VOR HALB ACHT"));
}

void TestQml::modelUpdatesOnTimeChange()
{
    auto source = std::make_unique<FakeTimeSource>(QTime(8, 0));
    FakeTimeSource *time = source.get();                       // beobachtend
    auto controller = std::make_unique<ClockController>(std::move(source));
    ClockController *ctrl = controller.get();                  // beobachtend
    WordClockModel model(std::move(controller));
    QSignalSpy spy(&model, &WordClockModel::litMaskChanged);

    time->setTime(QTime(8, 15));
    ctrl->update();

    QCOMPARE(spy.count(), 1);
    QCOMPARE(trueIndices(model.litMask()), WordClock().litCells(QTime(8, 15)));
}

void TestQml::pluginLoadsInQml()
{
    QQmlEngine engine;
    setupEngine(&engine);

    QQmlComponent component(&engine);
    component.setData("import de.h_da.wordclock\nWordClockModel {}\n", QUrl());
    std::unique_ptr<QObject> obj(component.create());
    QVERIFY2(obj, qPrintable(component.errorString()));

    QCOMPARE(obj->property("columns").toInt(), WordClock::Columns);
    QCOMPARE(obj->property("letters").toString(), WordClock::letters());
    const auto mask = obj->property("litMask").value<QList<bool>>();
    QCOMPARE(mask.size(), WordClock::letters().size());
    QVERIFY(trueIndices(mask).size() >= 5);                    // mindestens "ES IST"
}

void TestQml::viewRendersLitLetters()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString file = dir.filePath(QStringLiteral("view.qml"));
    QFile f(file);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write("import de.h_da.wordclock\nWordClockView { width: 600; height: 550 }\n");
    f.close();

    QQuickView view;
    setupEngine(view.engine());
    view.setSource(QUrl::fromLocalFile(file));
    QVERIFY2(view.status() == QQuickView::Ready,
             qPrintable(view.errors().isEmpty() ? QString() : view.errors().first().toString()));

    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));

    // Schriftgroesse folgt der Groesse (wie im Desktop-Widget)
    const int expected = int(std::min(600 / 12.2, 550 / 11.2) * 0.55);
    QCOMPARE(view.rootObject()->property("letterPixelSize").toInt(), expected);

    const QImage img = view.grabWindow();
    saveScreenshot(img, "qml-view.png");
    QVERIFY2(whitePixels(img) > 500, "keine leuchtenden Buchstaben gezeichnet");
}

// Das echte main.qml des Plasma-Pakets laedt mit dem Modul (WallpaperItem als Platzhalter)
void TestQml::plasmaMainQmlLoads()
{
    QQuickView view;
    setupEngine(view.engine());
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.resize(800, 600);
    view.setSource(QUrl::fromLocalFile(QStringLiteral(WC_PLASMA_MAIN_QML)));
    QVERIFY2(view.status() == QQuickView::Ready,
             qPrintable(view.errors().isEmpty() ? QString() : view.errors().first().toString()));

    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    const QImage img = view.grabWindow();
    saveScreenshot(img, "plasma-wallpaper.png");
    QVERIFY2(whitePixels(img) > 500, "Hintergrund zeigt keine Uhr");
}

void TestQml::plasmaMetadataIsValid()
{
    // Genau die Datei, die installiert wird: ungueltiges JSON verwirft Plasma stillschweigend
    QFile f(QStringLiteral(WC_PLASMA_METADATA));
    QVERIFY(f.open(QIODevice::ReadOnly));

    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    QVERIFY2(err.error == QJsonParseError::NoError, qPrintable(err.errorString()));
    QVERIFY(doc.isObject());

    const QJsonObject root = doc.object();
    QCOMPARE(root.value(QStringLiteral("KPackageStructure")).toString(), QStringLiteral("Plasma/Wallpaper"));
    QCOMPARE(root.value(QStringLiteral("X-Plasma-API-Minimum-Version")).toString(), QStringLiteral("6.0"));

    const QJsonObject plugin = root.value(QStringLiteral("KPlugin")).toObject();
    QCOMPARE(plugin.value(QStringLiteral("Id")).toString(), QStringLiteral("de.h_da.wordclock"));
    QCOMPARE(plugin.value(QStringLiteral("Version")).toString(), QStringLiteral(APP_VERSION));   // = WC_VERSION
    QCOMPARE(plugin.value(QStringLiteral("Name")).toString(), QStringLiteral("Word Clock"));
    QCOMPARE(plugin.value(QStringLiteral("Icon")).toString(), QStringLiteral(APP_ID));
}

int main(int argc, char *argv[])
{
    // Ohne Display und ohne GPU lauffaehig (Build-Server, make check)
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QT_QUICK_BACKEND", "software");

    QGuiApplication app(argc, argv);
    TestQml test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_qml.moc"
