// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QQmlEngine>
#include <QQmlExtensionPlugin>

#include "wordclockmodel.h"

// QML-Modul "de.h_da.wordclock": WordClockModel (C++) und WordClockView (QML, siehe qmldir)
class WordClockQmlPlugin : public QQmlExtensionPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlExtensionInterface_iid)

public:
    void registerTypes(const char *uri) override
    {
        Q_ASSERT(QLatin1String(uri) == QLatin1String("de.h_da.wordclock"));
        qmlRegisterType<WordClockModel>(uri, 1, 0, "WordClockModel");
    }
};

#include "wordclockplugin.moc"
