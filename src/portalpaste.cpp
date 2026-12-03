#include "portalpaste.h"

#include "logging.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>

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
}

void PortalPaste::prepare()
{
    if (m_step != Step::Idle) {
        return;
    }
    setStep(Step::Creating);
    request(QStringLiteral("CreateSession"), {}, {{QStringLiteral("session_handle_token"), QStringLiteral("memepick")}});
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

void PortalPaste::request(const QString &method, const QList<QVariant> &leadingArguments, QVariantMap options)
{
    const QString token = QStringLiteral("memepick%1").arg(++m_requestCount);
    options.insert(QStringLiteral("handle_token"), token);
    m_pendingRequestPath = QStringLiteral("%1/request/%2/%3").arg(portalPath, senderToken(), token);

    QDBusMessage call = QDBusMessage::createMethodCall(portalService, portalPath, remoteDesktop, method);
    call.setArguments(leadingArguments + QList<QVariant>{options});
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, method](QDBusPendingCallWatcher *finished) {
        finished->deleteLater();
        if (finished->isError()) {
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
    case Step::Ready:
        break;
    }
}

void PortalPaste::onSessionClosed()
{
    qCWarning(lcPaste) << "the portal closed the session; the next paste will open a new one";
    setStep(Step::Idle);
    m_session = {};
}

void PortalPaste::fail(const QString &reason)
{
    qCWarning(lcPaste).noquote() << "portal request failed:" << reason;
    setStep(Step::Idle);
    m_pasteWanted = false;
    m_session = {};
    Q_EMIT failed(reason);
}

void PortalPaste::sendKeys()
{
    m_pasteWanted = false;
    if (!m_strokes.isEmpty()) {
        qCWarning(lcPaste) << "paste requested while the previous one is still being sent; ignored";
        return;
    }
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
        qCInfo(lcPaste) << "Ctrl+V sent";
        return;
    }
    const auto [key, state] = m_strokes.takeFirst();
    QDBusMessage call = QDBusMessage::createMethodCall(portalService, portalPath, remoteDesktop, QStringLiteral("NotifyKeyboardKeycode"));
    call.setArguments({QVariant::fromValue(m_session), QVariantMap{}, key, state});
    // One event at a time, each acknowledged before the next: events the portal handles out of
    // order, or a release that silently fails, would leave Ctrl held down for the whole desktop.
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, key, state](QDBusPendingCallWatcher *finished) {
        finished->deleteLater();
        if (finished->isError()) {
            qCWarning(lcPaste) << "key" << key << (state == keyPressed ? "press" : "release") << "was refused:" << finished->error().name()
                               << finished->error().message();
        } else {
            qCDebug(lcPaste) << "key" << key << (state == keyPressed ? "pressed" : "released");
        }
        // Carry on even after a refusal, so a key that did go down still gets its release.
        sendNextStroke();
    });
}

void PortalPaste::setStep(Step step)
{
    static const char *const names[] = {"idle", "creating session", "selecting devices", "starting", "ready"};
    qCInfo(lcPaste) << "portal session:" << names[int(m_step)] << "->" << names[int(step)];
    m_step = step;
}
