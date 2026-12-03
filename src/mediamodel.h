#pragma once

#include "mediaitem.h"

#include <QAbstractListModel>
#include <optional>

class ThumbnailCache;

/** The media under one directory, filtered and ordered by a fuzzy query. */
class MediaModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString directory READ directory WRITE setDirectory NOTIFY directoryChanged)
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY queryChanged)
    Q_PROPERTY(int total READ total NOTIFY totalChanged)

public:
    enum Role {
        PathRole = Qt::UserRole + 1,
        NameRole,
        KindRole,
        ThumbnailRole,
    };

    explicit MediaModel(ThumbnailCache *thumbnails, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString directory() const;
    void setDirectory(const QString &directory);
    QString query() const;
    void setQuery(const QString &query);
    /** Number of media files in the directory, before filtering. */
    int total() const;

    std::optional<MediaItem> itemAt(int row) const;

    /** Rescans the directory in the background; the model only resets if the contents changed. */
    Q_INVOKABLE void refresh();

Q_SIGNALS:
    void directoryChanged();
    void queryChanged();
    void totalChanged();

private:
    void adopt(const QString &scannedDirectory, const QList<MediaItem> &items);
    void applyQuery();

    ThumbnailCache *m_thumbnails;
    QString m_directory;
    QString m_query;
    QList<MediaItem> m_all;
    QList<MediaItem> m_visible;
};
