#include "fuzzyrank.h"

#include <KFuzzyMatcher>

QStringList FuzzyRank::wordsOf(const QString &query)
{
    return query.split(QLatin1Char(' '), Qt::SkipEmptyParts);
}

std::optional<int> FuzzyRank::score(const QStringList &words, const QString &text)
{
    int total = 0;
    for (const QString &word : words) {
        const KFuzzyMatcher::Result result = KFuzzyMatcher::match(word, text);
        if (!result.matched) {
            return std::nullopt;
        }
        total += result.score;
    }
    return total;
}
