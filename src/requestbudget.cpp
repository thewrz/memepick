#include "requestbudget.h"

#include <algorithm>

RequestBudget::RequestBudget(int limit, std::chrono::seconds window)
    : m_limit(limit)
    , m_window(window)
{
}

int RequestBudget::limit() const
{
    return m_limit;
}

int RequestBudget::remaining(const QDateTime &now) const
{
    const QDateTime windowStart = now.addSecs(-m_window.count());
    const auto inWindow = std::ranges::count_if(m_spent, [&windowStart](const QDateTime &spent) {
        return spent > windowStart;
    });
    return std::max(0, m_limit - int(inWindow));
}

bool RequestBudget::spend(const QDateTime &now)
{
    if (remaining(now) == 0) {
        return false;
    }
    const QDateTime windowStart = now.addSecs(-m_window.count());
    m_spent.removeIf([&windowStart](const QDateTime &spent) {
        return spent <= windowStart;
    });
    m_spent.append(now);
    return true;
}

std::chrono::seconds RequestBudget::untilAvailable(const QDateTime &now) const
{
    if (remaining(now) > 0) {
        return std::chrono::seconds::zero();
    }
    // The window is full, so the oldest request still in it is the next to expire.
    const QDateTime oldest = m_spent.at(m_spent.size() - m_limit);
    return std::chrono::seconds(now.secsTo(oldest.addSecs(m_window.count())));
}
