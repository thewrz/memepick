#include "settings.h"

#include <KConfigGroup>
#include <KSharedConfig>
#include <kconfig_version.h>

#include <QStandardPaths>

namespace
{
KConfigGroup general()
{
    return KSharedConfig::openConfig()->group(QStringLiteral("General"));
}

KConfigGroup portalState()
{
    return KSharedConfig::openStateConfig()->group(QStringLiteral("Portal"));
}

/** Writes to disk before returning, so a setting survives whatever happens to the process next. */
void save(KConfigGroup &group)
{
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    group.syncNow();
#else
    group.sync();
#endif
}
}

QStringList Settings::directories()
{
    const KConfigGroup group = general();
    if (group.hasKey("Directories")) {
        return group.readPathEntry("Directories", QStringList());
    }
    // "Directory" is what versions before 1.0 wrote, when there was only one folder.
    return {group.readPathEntry("Directory", QStandardPaths::writableLocation(QStandardPaths::PicturesLocation))};
}

void Settings::setDirectories(const QStringList &directories)
{
    KConfigGroup group = general();
    group.writePathEntry("Directories", directories);
    group.deleteEntry("Directory");
    save(group);
}

QString Settings::configFilePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QLatin1Char('/') + KSharedConfig::openConfig()->name();
}

QString Settings::restoreToken()
{
    return portalState().readEntry("RestoreToken", QString());
}

void Settings::setRestoreToken(const QString &token)
{
    KConfigGroup group = portalState();
    group.writeEntry("RestoreToken", token);
    save(group);
}

QString Settings::gifForm()
{
    return general().readEntry("GifForm", QStringLiteral("gif"));
}

void Settings::setGifForm(const QString &form)
{
    KConfigGroup group = general();
    group.writeEntry("GifForm", form);
    save(group);
}

QString Settings::pasteMethod()
{
    return general().readEntry("PasteMethod", QStringLiteral("kwin"));
}

void Settings::setPasteMethod(const QString &method)
{
    KConfigGroup group = general();
    group.writeEntry("PasteMethod", method);
    save(group);
}

bool Settings::gifUnfiltered()
{
    return general().readEntry("GifUnfiltered", false);
}

void Settings::setGifUnfiltered(bool unfiltered)
{
    KConfigGroup group = general();
    group.writeEntry("GifUnfiltered", unfiltered);
    save(group);
}

QString Settings::gifKey()
{
    return KSharedConfig::openStateConfig()->group(QStringLiteral("Gif")).readEntry("KlipyKey", QString());
}

void Settings::setGifKey(const QString &key)
{
    KConfigGroup group = KSharedConfig::openStateConfig()->group(QStringLiteral("Gif"));
    group.writeEntry("KlipyKey", key);
    save(group);
}
