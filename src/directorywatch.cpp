#include "directorywatch.h"

#include <KDirWatch>

#include <utility>

DirectoryWatch::DirectoryWatch(std::chrono::milliseconds settle, QObject *parent)
    : QObject(parent)
    , m_watch(new KDirWatch(this))
{
    m_settle.setSingleShot(true);
    m_settle.setInterval(settle);
    connect(&m_settle, &QTimer::timeout, this, &DirectoryWatch::changed);

    // Restarting on every event is what turns a burst into one report after it has gone quiet.
    const auto restart = [this] {
        m_settle.start();
    };
    connect(m_watch, &KDirWatch::dirty, this, restart);
    connect(m_watch, &KDirWatch::created, this, restart);
    connect(m_watch, &KDirWatch::deleted, this, restart);
}

void DirectoryWatch::setDirectories(const QStringList &directories)
{
    for (const QString &directory : std::as_const(m_directories)) {
        m_watch->removeDir(directory);
    }
    m_directories = directories;
    for (const QString &directory : directories) {
        // WatchFiles as well: a file rewritten in place changes no directory entry.
        m_watch->addDir(directory, KDirWatch::WatchSubDirs | KDirWatch::WatchFiles);
    }
}
