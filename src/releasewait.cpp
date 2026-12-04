#include "releasewait.h"

#include <utility>

using namespace std::chrono_literals;

ReleaseWait::ReleaseWait(std::function<bool()> held, std::chrono::milliseconds patience, QObject *parent)
    : QObject(parent)
    , m_held(std::move(held))
    , m_patience(patience)
{
    m_poll.setInterval(10ms);
    connect(&m_poll, &QTimer::timeout, this, &ReleaseWait::check);
}

void ReleaseWait::then(std::function<void()> action)
{
    m_action = std::move(action);
    m_waited.start();
    check();
}

void ReleaseWait::cancel()
{
    m_poll.stop();
    m_action = nullptr;
}

void ReleaseWait::check()
{
    if (!m_action) {
        return;
    }
    if (m_held() && m_waited.durationElapsed() < m_patience) {
        m_poll.start();
        return;
    }
    m_poll.stop();
    std::exchange(m_action, nullptr)();
}
