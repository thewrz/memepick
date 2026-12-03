#pragma once

#include <QDateTime>
#include <QList>

#include <chrono>

/** A rolling-window allowance of requests, e.g. 100 per hour, counted locally. */
class RequestBudget
{
public:
    RequestBudget(int limit, std::chrono::seconds window);

    int limit() const;
    int remaining(const QDateTime &now) const;
    /** Takes one request from the allowance; false (and nothing taken) when none is left. */
    bool spend(const QDateTime &now);
    /** How long until a request can be spent again; zero when one is available now. */
    std::chrono::seconds untilAvailable(const QDateTime &now) const;

private:
    int m_limit;
    std::chrono::seconds m_window;
    /** When each request still inside the window was made, oldest first. */
    QList<QDateTime> m_spent;
};
