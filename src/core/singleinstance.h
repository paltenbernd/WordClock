// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SINGLEINSTANCE_H
#define SINGLEINSTANCE_H

#include <QObject>
#include <QString>

#include <memory>

class QLocalServer;

/*
 * Sorgt dafuer, dass pro Benutzer nur eine Instanz laeuft.
 *
 *   SingleInstance instance(SingleInstance::defaultKey(APP_ID));
 *   if (instance.notifyRunningInstance())
 *       return 0;                 // laufende Instanz wurde aktiviert
 *   instance.listen();            // ab jetzt: activationRequested() bei weiteren Starts
 */
class SingleInstance : public QObject {
    Q_OBJECT

public:
    explicit SingleInstance(const QString &key, QObject *parent = nullptr);
    ~SingleInstance() override;

    static QString defaultKey(const QString &appId);

    QString key() const { return m_key; }

    // true, wenn eine andere Instanz laeuft und benachrichtigt wurde
    bool notifyRunningInstance(int timeoutMs = 500) const;

    // Als erste Instanz auf weitere Starts lauschen
    bool listen();
    bool isListening() const;

Q_SIGNALS:
    void activationRequested();

private Q_SLOTS:
    void onNewConnection();   // weiterer Start hat sich gemeldet

private:
    QString m_key;
    std::unique_ptr<QLocalServer> m_server;
};

#endif // SINGLEINSTANCE_H
