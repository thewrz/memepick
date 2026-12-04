#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

#include <chrono>
#include <functional>

/**
 * Puts something off until the modifier keys are up. A pick made with Shift or Ctrl held is
 * followed by a synthetic Ctrl+V; sent while the modifier is still down, the app pasted into
 * sees a different shortcut (Ctrl+Shift+V) and ignores it.
 */
class ReleaseWait : public QObject
{
    Q_OBJECT

public:
    /** @p held says whether a modifier is down right now; after @p patience the wait ends regardless. */
    ReleaseWait(std::function<bool()> held, std::chrono::milliseconds patience, QObject *parent = nullptr);

    /** Runs @p action now if nothing is held, otherwise once it is released. Replaces an action still waiting. */
    void then(std::function<void()> action);
    /** Forgets the action still waiting, if any. */
    void cancel();

private:
    void check();

    std::function<bool()> m_held;
    std::chrono::milliseconds m_patience;
    std::function<void()> m_action;
    QTimer m_poll;
    QElapsedTimer m_waited;
};
