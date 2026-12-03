#pragma once

#include <QList>
#include <QString>
#include <QStringList>

struct Emoji {
    QString glyph;
    QString name;
    /** Extra search words, e.g. "happy" and "smile" for a grinning face. */
    QStringList keywords;
};

namespace EmojiDict
{
/**
 * Parses the payload of a Plasma emoji dictionary (`/usr/share/plasma/emoji/<locale>.dict`, the
 * data behind Plasma's own emoji picker). Returns an empty list if the data is not in that format.
 */
QList<Emoji> parse(const QByteArray &compressed);

/** @p base with every entry that @p overrides also has replaced by the override; new entries are appended. */
QList<Emoji> overlay(const QList<Emoji> &base, const QList<Emoji> &overrides);

/**
 * The installed dictionaries for @p localeNames, least specific first (e.g. {"en", "en_CA"}),
 * overlaid in that order: Plasma ships regional dictionaries as partial overrides of the language's.
 */
QList<Emoji> loadInstalled(const QStringList &localeNames);

/** What a query is matched against: the name first, then the keywords. */
QString searchText(const Emoji &emoji);
}
