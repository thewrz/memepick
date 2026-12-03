#include "emojimodel.h"

#include "fuzzyrank.h"

#include <QLocale>

EmojiModel::EmojiModel(QObject *parent)
    : QAbstractListModel(parent)
{
    const QLocale locale = QLocale::system();
    // Loaded once and kept: the dictionary is a few thousand short strings.
    m_all = EmojiDict::loadInstalled({QLocale::languageToCode(locale.language()), locale.name()});
    if (m_all.isEmpty()) {
        m_all = EmojiDict::loadInstalled({QStringLiteral("en")});
    }
    m_visible = m_all;
}

int EmojiModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visible.size();
}

QVariant EmojiModel::data(const QModelIndex &index, int role) const
{
    const auto emoji = itemAt(index.row());
    if (!emoji) {
        return {};
    }
    switch (role) {
    case GlyphRole:
        return emoji->glyph;
    case NameRole:
        return emoji->name;
    default:
        return {};
    }
}

QHash<int, QByteArray> EmojiModel::roleNames() const
{
    return {{GlyphRole, "glyph"}, {NameRole, "name"}};
}

void EmojiModel::setQuery(const QString &query)
{
    beginResetModel();
    m_visible = FuzzyRank::rank(m_all, query, EmojiDict::searchText);
    endResetModel();
}

std::optional<Emoji> EmojiModel::itemAt(int row) const
{
    return row >= 0 && row < m_visible.size() ? std::optional<Emoji>(m_visible.at(row)) : std::nullopt;
}
