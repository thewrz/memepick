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
 * start silently.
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

Q_SIGNALS:
    void restoreTokenChanged(const QString &token);
    void failed(const QString &reason);

private Q_SLOTS:
    void onResponse(uint code, const QVariantMap &results);
    void onSessionClosed();

private:
    enum class Step {
        Idle,
        Creating,
        Selecting,
        Starting,
        Ready,
    };

    void request(const QString &method, const QList<QVariant> &leadingArguments, QVariantMap options);
    void fail(const QString &reason);
    void sendKeys();
    void sendNextStroke();
    void setStep(Step step);

    Step m_step = Step::Idle;
    bool m_pasteWanted = false;
    /** Key events of the paste in progress that are still to be sent, as (evdev code, state). */
    QList<std::pair<int, uint>> m_strokes;
    int m_requestCount = 0;
    QString m_pendingRequestPath;
    QString m_restoreToken;
    QDBusObjectPath m_session;
};
