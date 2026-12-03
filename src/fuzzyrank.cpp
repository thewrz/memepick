#include "fuzzyrank.h"

#include <KFuzzyMatcher>

#include <algorithm>
#include <optional>

namespace
{
struct Scored {
    MediaItem item;
    int score;
};

/** Sum of the per-word scores, or nullopt as soon as one word does not match. */
std::optional<int> scoreAgainst(const QStringList &words, const QString &name)
{
    int total = 0;
    for (const QString &word : words) {
        const KFuzzyMatcher::Result result = KFuzzyMatcher::match(word, name);
        if (!result.matched) {
            return std::nullopt;
        }
        total += result.score;
    }
    return total;
}
}

QList<MediaItem> FuzzyRank::rank(const QList<MediaItem> &items, const QString &query)
{
    const QStringList words = query.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (words.isEmpty()) {
        return items;
    }

    QList<Scored> scored;
    for (const MediaItem &item : items) {
        if (const auto score = scoreAgainst(words, item.name)) {
            scored.append({item, *score});
        }
    }
    // Stable, so equally good matches keep the newest-first order of the input.
    std::ranges::stable_sort(scored, [](const Scored &a, const Scored &b) {
        return a.score != b.score ? a.score > b.score : a.item.name.size() < b.item.name.size();
    });

    QList<MediaItem> ranked;
    ranked.reserve(scored.size());
    for (const Scored &entry : scored) {
        ranked.append(entry.item);
    }
    return ranked;
}
