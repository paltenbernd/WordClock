// SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "singleinstance.h"

#include <QLocalServer>
#include <QLocalSocket>

SingleInstance::SingleInstance(const QString &key, QObject *parent)
    : QObject(parent)
    , m_key(key)
{
}

SingleInstance::~SingleInstance() = default;

QString SingleInstance::defaultKey(const QString &appId)
{
    return appId + QLatin1Char('-') + qEnvironmentVariable("USER", QStringLiteral("user"));
}

bool SingleInstance::notifyRunningInstance(int timeoutMs) const
{
    QLocalSocket socket;
    socket.connectToServer(m_key);
    if (!socket.waitForConnected(timeoutMs))
        return false;

    socket.write("activate");
    socket.waitForBytesWritten(timeoutMs);
    socket.disconnectFromServer();
    return true;
}

bool SingleInstance::listen()
{
    if (isListening())
        return true;

    auto server = std::make_unique<QLocalServer>();
    server->setSocketOptions(QLocalServer::UserAccessOption);

    QLocalServer::removeServer(m_key);   // verwaisten Socket nach einem Absturz entfernen
    if (!server->listen(m_key))
        return false;

    connect(server.get(), &QLocalServer::newConnection, this, &SingleInstance::onNewConnection);

    m_server = std::move(server);
    return true;
}

void SingleInstance::onNewConnection()
{
    while (QLocalSocket *socket = m_server->nextPendingConnection()) {
        connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
        Q_EMIT activationRequested();
    }
}

bool SingleInstance::isListening() const
{
    return m_server && m_server->isListening();
}
