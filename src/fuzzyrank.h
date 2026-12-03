#pragma once

#include <QList>
#include <QString>
#include <QStringList>

#include <algorithm>
#include <optional>

namespace FuzzyRank
{
QStringList wordsOf(const QString &query);

/** Sum of the fuzzy scores of every word against @p text, or nullopt when any word does not match. */
std::optional<int> score(const QStringList &words, const QString &text);

/**
 * The items whose text (as given by @p textOf) fuzzy-matches every whitespace-separated word of
 * @p query, best match first. An empty query returns @p items unchanged.
 */
template<typename Item, typename TextOf>
QList<Item> rank(const QList<Item> &items, const QString &query, TextOf textOf)
{
    const QStringList words = wordsOf(query);
    if (words.isEmpty()) {
        return items;
    }

    struct Scored {
        const Item *item;
        int score;
        qsizetype length;
    };
    QList<Scored> scored;
    for (const Item &item : items) {
        const QString text = textOf(item);
        if (const auto matched = score(words, text)) {
            scored.append({&item, *matched, text.size()});
        }
    }
    // Stable, so equally good matches keep the order of the input.
    std::ranges::stable_sort(scored, [](const Scored &a, const Scored &b) {
        return a.score != b.score ? a.score > b.score : a.length < b.length;
    });

    QList<Item> ranked;
    ranked.reserve(scored.size());
    for (const Scored &entry : scored) {
        ranked.append(*entry.item);
    }
    return ranked;
}
}
