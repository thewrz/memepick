#include "searchsettle.h"

using namespace std::chrono_literals;

SearchSettle::SearchSettle(QObject *parent)
    : QObject(parent)
{
    m_pause.setSingleShot(true);
    connect(&m_pause, &QTimer::timeout, this, &SearchSettle::update);
}

bool SearchSettle::isSettled() const
{
    return m_settled;
}

void SearchSettle::restart(std::chrono::milliseconds pause)
{
    if (pause > 0ms) {
        m_pause.start(pause);
    } else {
        m_pause.stop();
    }
    update();
}

void SearchSettle::setBusy(bool busy)
{
    m_busy = busy;
    update();
}

void SearchSettle::update()
{
    const bool settled = !m_pause.isActive() && !m_busy;
    if (settled == m_settled) {
        return;
    }
    m_settled = settled;
    Q_EMIT settledChanged();
}
