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

QString Settings::directory()
{
    return general().readPathEntry("Directory", QStandardPaths::writableLocation(QStandardPaths::PicturesLocation));
}

void Settings::setDirectory(const QString &directory)
{
    KConfigGroup group = general();
    group.writePathEntry("Directory", directory);
    group.sync();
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
