#pragma once

#include "favorites.h"

#include <QAbstractListModel>
#include <optional>

/** The starred items of every mode, persisted to disk and filtered by a fuzzy query on their captions. */
class FavoritesModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        TypeRole = Qt::UserRole + 1,
        NameRole,
        CaptionRole,
        KindRole,
        PathRole,
        ThumbnailRole,
        GlyphRole,
        PreviewRole,
    };

    explicit FavoritesModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setQuery(const QString &query);
    std::optional<Favorite> itemAt(int row) const;
    bool contains(const QString &type, const QString &id) const;
    /** Stars @p favorite, or unstars it if it already is one, and saves. */
    void toggle(const Favorite &favorite);

Q_SIGNALS:
    void changed();
    void saveFailed(const QString &reason);

private:
    void applyQuery();

    QString m_query;
    QList<Favorite> m_all;
    QList<Favorite> m_visible;
};
