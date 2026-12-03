// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QApplication>
#include <QIcon>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

#include <memory>

#include "clockcontroller.h"
#include "mainwindow.h"

#ifndef Q_OS_WASM
#include "singleinstance.h"
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("wordclock"));
    QApplication::setApplicationDisplayName(QStringLiteral("Word Clock"));
    QApplication::setApplicationVersion(QStringLiteral(APP_VERSION));
    QApplication::setOrganizationDomain(QStringLiteral("h-da.de"));
    QApplication::setDesktopFileName(QStringLiteral(APP_ID));   // Wayland app_id -> .desktop/Icon
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/" APP_ID ".svg")));
    QApplication::setQuitOnLastWindowClosed(true);              // Fenster zu = Programm beendet

#ifndef Q_OS_WASM
    // Einzelinstanz: zweiten Start an die laufende Instanz weiterreichen.
    // (Im Browser ist jeder Tab eigenstaendig; QLocalServer gibt es dort nicht.)
    SingleInstance instance(SingleInstance::defaultKey(QStringLiteral(APP_ID)));
    if (instance.notifyRunningInstance())
        return 0;
#endif

    // Uebersetzungen: Qt-eigene Texte und die der Anwendung
    QTranslator qtTranslator;
    if (qtTranslator.load(QLocale(), QStringLiteral("qtbase"), QStringLiteral("_"),
                          QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        QApplication::installTranslator(&qtTranslator);

    QTranslator appTranslator;
    if (appTranslator.load(QLocale(), QStringLiteral("wordclock"), QStringLiteral("_"),
                           QStringLiteral(":/i18n")))
        QApplication::installTranslator(&appTranslator);

    MainWindow window(std::make_unique<ClockController>());

#ifdef Q_OS_WASM
    // Im Browser fuellt das Fenster den Seitenbereich; Menue per Rechtsklick
    window.showFullScreen();
#else
    QObject::connect(&instance, &SingleInstance::activationRequested,
                     &window, &MainWindow::bringToFront);
    instance.listen();
    window.show();
#endif

    return QApplication::exec();
}
