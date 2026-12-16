#include "portalpaste.h"

#include "logging.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusServiceWatcher>
#include <QGuiApplication>

#include <linux/input-event-codes.h>

namespace
{
const QString portalService = QStringLiteral("org.freedesktop.portal.Desktop");
const QString portalPath = QStringLiteral("/org/freedesktop/portal/desktop");
const QString remoteDesktop = QStringLiteral("org.freedesktop.portal.RemoteDesktop");
constexpr uint keyboardDevice = 1;
constexpr uint persistUntilRevoked = 2;
constexpr uint keyReleased = 0;
constexpr uint keyPressed = 1;

/** The portal derives request and session paths from the caller's unique bus name. */
QString senderToken()
{
    return QDBusConnection::sessionBus().baseService().mid(1).replace(QLatin1Char('.'), QLatin1Char('_'));
}
}

PortalPaste::PortalPaste(const QString &restoreToken, QObject *parent)
    : QObject(parent)
    , m_restoreToken(restoreToken)
{
    // An empty path subscribes to every request's Response; onResponse filters on the path.
    QDBusConnection::sessionBus().connect(portalService,
                                          QString(),
                                          QStringLiteral("org.freedesktop.portal.Request"),
                                          QStringLiteral("Response"),
                                          this,
                                          SLOT(onResponse(uint, QVariantMap)));
    // A portal that exits does not close its sessions first; its bus name changing hands is the only sign.
    auto *watcher = new QDBusServiceWatcher(portalService, QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &PortalPaste::onPortalOwnerChanged);
}

void PortalPaste::prepare()
{
    if (m_step != Step::Idle) {
        return;
    }
    setStep(Step::Registering);
    // The portal keeps the permission per app ID. Qt registers the ID too, but when it gets to it
    // depends on timing: a session opened before that belongs to nobody, one opened after it to
    // memepick, and the restore token of the one is refused for the other with a new prompt.
    QDBusMessage call = QDBusMessage::createMethodCall(portalService, portalPath, QStringLiteral("org.freedesktop.host.portal.Registry"), QStringLiteral("Register"));
    call.setArguments({QGuiApplication::desktopFileName(), QVariantMap{}});
    const int attempt = ++m_requestCount;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, attempt](QDBusPendingCallWatcher *finished) {
        finished->deleteLater();
        if (m_step != Step::Registering || attempt != m_requestCount) {
            return;
        }
        if (finished->isError()) {
            // Qt may have been first, and older portals have no registry; a session works either way.
            qCDebug(lcPaste) << "app ID not registered:" << finished->error().message();
        }
        createSession();
    });
}

void PortalPaste::createSession()
{
    setStep(Step::Creating);
    // Never reused: a session given up on while it was being created may still exist.
    const QString token = QStringLiteral("memepick%1").arg(m_requestCount);
    request(QStringLiteral("CreateSession"), {}, {{QStringLiteral("session_handle_token"), token}});
}

void PortalPaste::paste()
{
    if (m_step == Step::Ready) {
        sendKeys();
        return;
    }
    qCInfo(lcPaste) << "paste requested before the portal session is ready; it will follow once it is";
    m_pasteWanted = true;
    prepare();
}

void PortalPaste::release()
{
    m_reopenWanted = false;
    if (m_step == Step::Idle) {
        return;
    }
    closeSession();
    dropSession();
}

void PortalPaste::request(const QString &method, const QList<QVariant> &leadingArguments, QVariantMap options)
{
    const QString token = QStringLiteral("memepick%1").arg(++m_requestCount);
    options.insert(QStringLiteral("handle_token"), token);
    const QString path = QStringLiteral("%1/request/%2/%3").arg(portalPath, senderToken(), token);
    m_pendingRequestPath = path;

    QDBusMessage call = QDBusMessage::createMethodCall(portalService, portalPath, remoteDesktop, method);
    call.setArguments(leadingArguments + QList<QVariant>{options});
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, method, path](QDBusPendingCallWatcher *finished) {
        finished->deleteLater();
        // A request given up on, because the portal restarted, must not fail the one that replaced it.
        if (finished->isError() && path == m_pendingRequestPath) {
            fail(QStringLiteral("%1: %2").arg(method, finished->error().message()));
        }
    });
}

void PortalPaste::onResponse(uint code, const QVariantMap &results)
{
    if (message().path() != m_pendingRequestPath) {
        return;
    }
    m_pendingRequestPath.clear();
    if (code != 0) {
        fail(code == 1 ? tr("Permission to send the paste keystroke was declined") : tr("The desktop portal ended the request"));
        return;
    }

    const QVariant session = QVariant::fromValue(m_session);
    switch (m_step) {
    case Step::Creating: {
        m_session = QDBusObjectPath(results.value(QStringLiteral("session_handle")).toString());
        QDBusConnection::sessionBus().connect(portalService,
                                              m_session.path(),
                                              QStringLiteral("org.freedesktop.portal.Session"),
                                              QStringLiteral("Closed"),
                                              this,
                                              SLOT(onSessionClosed()));
        QVariantMap options{{QStringLiteral("types"), keyboardDevice}, {QStringLiteral("persist_mode"), persistUntilRevoked}};
        if (!m_restoreToken.isEmpty()) {
            options.insert(QStringLiteral("restore_token"), m_restoreToken);
        }
        setStep(Step::Selecting);
        request(QStringLiteral("SelectDevices"), {QVariant::fromValue(m_session)}, options);
        break;
    }
    case Step::Selecting:
        setStep(Step::Starting);
        request(QStringLiteral("Start"), {session, QString()}, {});
        break;
    case Step::Starting:
        setStep(Step::Ready);
        m_restoreToken = results.value(QStringLiteral("restore_token")).toString();
        Q_EMIT restoreTokenChanged(m_restoreToken);
        if (m_pasteWanted) {
            sendKeys();
        }
        break;
    case Step::Idle:
    case Step::Registering:
    case Step::Ready:
        break;
    }
}

void PortalPaste::onSessionClosed()
{
    qCWarning(lcPaste) << "the portal closed the session; the next paste will open a new one";
    loseSession(tr("The desktop portal closed the session"));
}

void PortalPaste::onPortalOwnerChanged(const QString &, const QString &oldOwner, const QString &newOwner)
{
    if (!oldOwner.isEmpty() && m_step != Step::Idle) {
        qCWarning(lcPaste) << "the portal went away and took the session with it";
        m_reopenWanted = true;
        loseSession(tr("The desktop portal restarted"));
    }
    if (!newOwner.isEmpty() && m_reopenWanted) {
        m_reopenWanted = false;
        prepare();
    }
}

void PortalPaste::fail(const QString &reason)
{
    qCWarning(lcPaste).noquote() << "portal request failed:" << reason;
    dropSession();
    Q_EMIT failed(reason);
}

void PortalPaste::loseSession(const QString &reason)
{
    // Not carried over to a new session: by then another window may have the focus.
    const bool pasteLost = m_pasteWanted || !m_strokes.isEmpty();
    dropSession();
    if (pasteLost) {
        Q_EMIT failed(reason);
    }
}

void PortalPaste::dropSession()
{
    setStep(Step::Idle);
    m_pasteWanted = false;
    m_strokes.clear();
    m_pendingRequestPath.clear();
    m_session = {};
}

void PortalPaste::closeSession()
{
    if (m_session.path().isEmpty()) {
        return;
    }
    QDBusConnection::sessionBus().send(
        QDBusMessage::createMethodCall(portalService, m_session.path(), QStringLiteral("org.freedesktop.portal.Session"), QStringLiteral("Close")));
}

void PortalPaste::sendKeys()
{
    m_pasteWanted = false;
    if (!m_strokes.isEmpty()) {
        qCWarning(lcPaste) << "paste requested while the previous one is still being sent; ignored";
        return;
    }
    m_strokeRefused = false;
    // Evdev key codes are positional: this is the physical Ctrl and the key in the QWERTY "V" spot.
    m_strokes = {
        {KEY_LEFTCTRL, keyPressed},
        {KEY_V, keyPressed},
        {KEY_V, keyReleased},
        {KEY_LEFTCTRL, keyReleased},
    };
    qCInfo(lcPaste) << "sending Ctrl+V";
    sendNextStroke();
}

void PortalPaste::sendNextStroke()
{
    if (m_strokes.isEmpty()) {
        finishKeys();
        return;
    }
    const auto [key, state] = m_strokes.takeFirst();
    QDBusMessage call = QDBusMessage::createMethodCall(portalService, portalPath, remoteDesktop, QStringLiteral("NotifyKeyboardKeycode"));
    call.setArguments({QVariant::fromValue(m_session), QVariantMap{}, key, state});
    // One event at a time, each acknowledged before the next: events the portal handles out of
    // order, or a release that silently fails, would leave Ctrl held down for the whole desktop.
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, key, state, session = m_session](QDBusPendingCallWatcher *finished) {
        finished->deleteLater();
        if (session != m_session) {
            return;
        }
        if (finished->isError()) {
            m_strokeRefused = true;
            qCWarning(lcPaste) << "key" << key << (state == keyPressed ? "press" : "release") << "was refused:" << finished->error().name()
                               << finished->error().message();
        } else {
            qCDebug(lcPaste) << "key" << key << (state == keyPressed ? "pressed" : "released");
        }
        // Carry on even after a refusal, so a key that did go down still gets its release.
        sendNextStroke();
    });
}

void PortalPaste::finishKeys()
{
    if (!m_strokeRefused) {
        qCInfo(lcPaste) << "Ctrl+V sent";
        return;
    }
    // Whatever made the portal refuse, the session is no use any more; the next paste opens a new one.
    closeSession();
    fail(tr("The desktop portal refused the keystroke"));
}

void PortalPaste::setStep(Step step)
{
    static const char *const names[] = {"idle", "registering", "creating session", "selecting devices", "starting", "ready"};
    qCInfo(lcPaste) << "portal session:" << names[int(m_step)] << "->" << names[int(step)];
    m_step = step;
}
