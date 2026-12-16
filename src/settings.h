#pragma once

#include <QString>
#include <QStringList>

/** Persisted choices (`memepickrc`) and portal state (the state config, kept out of dotfiles). */
namespace Settings
{
/** The folders media is picked from; the Pictures folder until the user chooses. */
QStringList directories();
void setDirectories(const QStringList &directories);
/** Where the settings live, for showing to the user: a plain-text file they may edit by hand. */
QString configFilePath();
QString restoreToken();
void setRestoreToken(const QString &token);
/** The form an online GIF is pasted in on a plain Enter: "gif", "video" or "link". */
QString gifForm();
void setGifForm(const QString &form);
/** How a pick is pasted: "kwin", "portal" or "manual". */
QString pasteMethod();
void setPasteMethod(const QString &method);
/** Whether GIF search turns KLIPY's content filter off and shows NSFW results. Off until chosen. */
bool gifUnfiltered();
void setGifUnfiltered(bool unfiltered);
/** The KLIPY API key. Kept with the state, not the settings, so it never rides along in synced dotfiles. */
QString gifKey();
void setGifKey(const QString &key);
}
