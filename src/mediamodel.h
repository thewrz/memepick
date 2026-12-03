#pragma once

#include "directorywatch.h"
#include "mediaitem.h"

#include <QAbstractListModel>
#include <optional>

class ThumbnailCache;

/** The media under the chosen directories, filtered and ordered by a fuzzy query. */
class MediaModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int total READ total NOTIFY totalChanged)

public:
    enum Role {
        PathRole = Qt::UserRole + 1,
        NameRole,
        CaptionRole,
        KindRole,
        ThumbnailRole,
    };

    explicit MediaModel(ThumbnailCache *thumbnails, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QStringList directories() const;
    void setDirectories(const QStringList &directories);
    void setQuery(const QString &query);
    /** Number of media files in the directories, before filtering. */
    int total() const;

    std::optional<MediaItem> itemAt(int row) const;

    /**
     * Rescans the directories in the background; the model only resets if the contents changed.
     * Also runs by itself whenever something under the directories changes on disk. A call made
     * while a scan is running is not lost: one more scan follows it.
     */
    Q_INVOKABLE void refresh();

Q_SIGNALS:
    void totalChanged();

private:
    void adopt(const QStringList &scannedDirectories, const QList<MediaItem> &items);
    void applyQuery();

    ThumbnailCache *m_thumbnails;
    DirectoryWatch m_watch;
    bool m_scanning = false;
    /** Something changed after the running scan started, so its result is already out of date. */
    bool m_rescanWanted = false;
    QStringList m_directories;
    QString m_query;
    QList<MediaItem> m_all;
    QList<MediaItem> m_visible;
};
