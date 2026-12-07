#include "settings.h"

#include <KConfigGroup>
#include <KSharedConfig>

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
    group.sync();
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
    group.sync();
}

QString Settings::gifForm()
{
    return general().readEntry("GifForm", QStringLiteral("gif"));
}

void Settings::setGifForm(const QString &form)
{
    KConfigGroup group = general();
    group.writeEntry("GifForm", form);
    group.sync();
}

bool Settings::gifUnfiltered()
{
    return general().readEntry("GifUnfiltered", false);
}

void Settings::setGifUnfiltered(bool unfiltered)
{
    KConfigGroup group = general();
    group.writeEntry("GifUnfiltered", unfiltered);
    group.sync();
}

QString Settings::gifKey()
{
    return KSharedConfig::openStateConfig()->group(QStringLiteral("Gif")).readEntry("KlipyKey", QString());
}

void Settings::setGifKey(const QString &key)
{
    KConfigGroup group = KSharedConfig::openStateConfig()->group(QStringLiteral("Gif"));
    group.writeEntry("KlipyKey", key);
    group.sync();
}
