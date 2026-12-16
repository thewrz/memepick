#pragma once

#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QObject>

#include <linux/input-event-codes.h>

namespace FakePortalNames
{
inline const QString portalService = QStringLiteral("org.freedesktop.portal.Desktop");
inline const QString portalPath = QStringLiteral("/org/freedesktop/portal/desktop");
inline const QString appId = QStringLiteral("io.github.thewrz.memepick");
inline const QList<std::pair<int, uint>> ctrlV{{KEY_LEFTCTRL, 1}, {KEY_V, 1}, {KEY_V, 0}, {KEY_LEFTCTRL, 0}};
}

/** The part of the portal an app outside a sandbox tells its ID to. Portals before 1.20 lack it. */
class FakeRegistry : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.host.portal.Registry")

public:
    explicit FakeRegistry(QObject *portal)
        : QDBusAbstractAdaptor(portal)
    {
    }

    QString registeredId;

public Q_SLOTS:
    void Register(const QString &id, const QVariantMap &)
    {
        registeredId = id;
    }
};

/** An open session, which its app may close. */
class FakeSession : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.portal.Session")

public:
    using QObject::QObject;

Q_SIGNALS:
    void closeRequested();

public Q_SLOTS:
    void Close()
    {
        Q_EMIT closeRequested();
    }
};

/** Stands in for xdg-desktop-portal, on its own bus connection like the separate process it is. */
class FakePortal : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.portal.RemoteDesktop")

public:
    explicit FakePortal(bool withRegistry = true)
        : m_bus(QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("fake-portal-%1").arg(++s_started)))
    {
        if (withRegistry) {
            m_registry = new FakeRegistry(this);
        }
        m_bus.registerObject(FakePortalNames::portalPath, this, QDBusConnection::ExportAllSlots | QDBusConnection::ExportAdaptors);
        m_running = m_bus.registerService(FakePortalNames::portalService);
    }

    /** Goes away the way a stopped process does: without closing its sessions first. */
    ~FakePortal() override
    {
        const QString name = m_bus.name();
        m_bus = QDBusConnection(QString());
        QDBusConnection::disconnectFromBus(name);
    }

    bool isRunning() const
    {
        return m_running;
    }

    void closeSession()
    {
        m_bus.send(QDBusMessage::createSignal(m_session, QStringLiteral("org.freedesktop.portal.Session"), QStringLiteral("Closed")));
        m_session.clear();
    }

    void forgetSession()
    {
        m_session.clear();
    }

    /** The key events accepted, as (evdev code, state). */
    QList<std::pair<int, uint>> keys;
    /** The restore token each session was opened with. */
    QStringList restoreTokens;
    /** Who each session belongs to. The real portal only honours a restore token for the same app ID. */
    QStringList sessionOwners;
    int sessionsStarted = 0;
    /** Sessions the app closed itself. */
    int sessionsClosed = 0;
    /** Leaves Start unanswered, like a permission prompt nobody has reacted to. */
    bool holdStart = false;

public Q_SLOTS:
    QDBusObjectPath CreateSession(const QVariantMap &options)
    {
        sessionOwners.append(m_registry ? m_registry->registeredId : QString());
        m_session = QStringLiteral("%1/session/%2/%3").arg(FakePortalNames::portalPath, sender(), options.value(QStringLiteral("session_handle_token")).toString());
        auto *session = new FakeSession(this);
        connect(session, &FakeSession::closeRequested, this, [this, path = m_session] {
            ++sessionsClosed;
            if (path == m_session) {
                m_session.clear();
            }
        });
        m_bus.registerObject(m_session, session, QDBusConnection::ExportAllSlots);
        return respond(options, {{QStringLiteral("session_handle"), m_session}});
    }

    QDBusObjectPath SelectDevices(const QDBusObjectPath &session, const QVariantMap &options)
    {
        if (!isCurrent(session)) {
            return {};
        }
        restoreTokens.append(options.value(QStringLiteral("restore_token")).toString());
        return respond(options, {});
    }

    QDBusObjectPath Start(const QDBusObjectPath &session, const QString &, const QVariantMap &options)
    {
        if (!isCurrent(session)) {
            return {};
        }
        if (holdStart) {
            return requestPath(options);
        }
        ++sessionsStarted;
        return respond(options, {{QStringLiteral("restore_token"), QStringLiteral("token-%1").arg(s_started)}});
    }

    void NotifyKeyboardKeycode(const QDBusObjectPath &session, const QVariantMap &, int key, uint state)
    {
        if (isCurrent(session)) {
            keys.append({key, state});
        }
    }

private:
    QString sender() const
    {
        return message().service().mid(1).replace(QLatin1Char('.'), QLatin1Char('_'));
    }

    QDBusObjectPath requestPath(const QVariantMap &options) const
    {
        return QDBusObjectPath(QStringLiteral("%1/request/%2/%3").arg(FakePortalNames::portalPath, sender(), options.value(QStringLiteral("handle_token")).toString()));
    }

    QDBusObjectPath respond(const QVariantMap &options, const QVariantMap &results)
    {
        const QDBusObjectPath path = requestPath(options);
        QDBusMessage response = QDBusMessage::createSignal(path.path(), QStringLiteral("org.freedesktop.portal.Request"), QStringLiteral("Response"));
        response.setArguments({0u, results});
        m_bus.send(response);
        return path;
    }

    bool isCurrent(const QDBusObjectPath &session)
    {
        if (!m_session.isEmpty() && session.path() == m_session) {
            return true;
        }
        sendErrorReply(QDBusError::AccessDenied, QStringLiteral("Invalid session"));
        return false;
    }

    static inline int s_started = 0;
    QDBusConnection m_bus;
    FakeRegistry *m_registry = nullptr;
    QString m_session;
    bool m_running = false;
};
