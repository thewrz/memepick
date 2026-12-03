#pragma once

#include <QObject>
#include <QStringList>
#include <QTimer>

#include <chrono>

class KDirWatch;

/**
 * Tells when anything under a set of folders was added, removed, renamed or rewritten, so the
 * index can follow the disk without waiting for the picker to be opened.
 */
class DirectoryWatch : public QObject
{
    Q_OBJECT

public:
    /** A burst of changes (a bulk rename, a sync) is reported once, @p settle after its last one. */
    explicit DirectoryWatch(std::chrono::milliseconds settle, QObject *parent = nullptr);

    /** Watches exactly @p directories and everything below them; folders left out are dropped. */
    void setDirectories(const QStringList &directories);

Q_SIGNALS:
    void changed();

private:
    KDirWatch *m_watch;
    QStringList m_directories;
    QTimer m_settle;
};
