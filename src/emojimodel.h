#pragma once

#include "emojidict.h"

#include <QAbstractListModel>
#include <optional>

/** The installed emoji dictionary, filtered and ordered by a fuzzy query over names and keywords. */
class EmojiModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        GlyphRole = Qt::UserRole + 1,
        NameRole,
    };

    explicit EmojiModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setQuery(const QString &query);
    std::optional<Emoji> itemAt(int row) const;

private:
    QList<Emoji> m_all;
    QList<Emoji> m_visible;
};
