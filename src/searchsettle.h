#pragma once

#include <QObject>
#include <QTimer>

#include <chrono>

/**
 * Says when a search has come to rest: typing has paused and no results are on their way. The
 * preview of the first result waits for this, so it does not flash up over results that are
 * about to be replaced.
 */
class SearchSettle : public QObject
{
    Q_OBJECT

public:
    explicit SearchSettle(QObject *parent = nullptr);

    bool isSettled() const;
    /** The query changed; the search is unsettled until @p pause passes without another change. */
    void restart(std::chrono::milliseconds pause);
    /** Whether results for the query are still being fetched. */
    void setBusy(bool busy);

Q_SIGNALS:
    void settledChanged();

private:
    void update();

    QTimer m_pause;
    bool m_busy = false;
    bool m_settled = true;
};
