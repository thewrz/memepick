#pragma once

#include <QString>

/** Persisted choices (`memepickrc`) and portal state (the state config, kept out of dotfiles). */
namespace Settings
{
QString directory();
void setDirectory(const QString &directory);
QString restoreToken();
void setRestoreToken(const QString &token);
/** The KLIPY API key. Kept with the state, not the settings, so it never rides along in synced dotfiles. */
QString gifKey();
void setGifKey(const QString &key);
}
