#pragma once

#include <QDBusContext>
#include <QDBusObjectPath>
#include <QList>
#include <QObject>
#include <QVariantMap>

/**
 * Sends Ctrl+V to the focused window through the XDG RemoteDesktop portal.
 *
 * The portal asks the user for consent once; the restore token it hands back makes later sessions
 * start silently. A session dies with the portal process that opened it, so a restarted portal gets
 * a new one straight away.
 */
class PortalPaste : public QObject, protected QDBusContext
{
    Q_OBJECT

public:
    explicit PortalPaste(const QString &restoreToken, QObject *parent = nullptr);

    /** Opens the portal session ahead of time so the consent prompt never interrupts a paste. */
    void prepare();
    /** Sends Ctrl+V, opening the session first when there is none. */
    void paste();
    /** Closes the session, or gives up opening one, until the next prepare() or paste(). */
    void release();

Q_SIGNALS:
    void restoreTokenChanged(const QString &token);
    void failed(const QString &reason);

private Q_SLOTS:
    void onResponse(uint code, const QVariantMap &results);
    void onSessionClosed();
    void onPortalOwnerChanged(const QString &service, const QString &oldOwner, const QString &newOwner);

private:
    enum class Step {
        Idle,
        Registering,
        Creating,
        Selecting,
        Starting,
        Ready,
    };

    void createSession();
    void request(const QString &method, const QList<QVariant> &leadingArguments, QVariantMap options);
    void fail(const QString &reason);
    /** Drops a session the portal ended, reporting @p reason if that cost a paste. */
    void loseSession(const QString &reason);
    /** Forgets the session and whatever was under way in it. */
    void dropSession();
    void closeSession();
    void sendKeys();
    void sendNextStroke();
    void finishKeys();
    void setStep(Step step);

    Step m_step = Step::Idle;
    bool m_pasteWanted = false;
    /** The portal went away while it had a session of ours, or was opening one. */
    bool m_reopenWanted = false;
    bool m_strokeRefused = false;
    /** Key events of the paste in progress that are still to be sent, as (evdev code, state). */
    QList<std::pair<int, uint>> m_strokes;
    int m_requestCount = 0;
    QString m_pendingRequestPath;
    QString m_restoreToken;
    QDBusObjectPath m_session;
};
