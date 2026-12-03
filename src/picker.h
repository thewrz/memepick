#pragma once

#include <QObject>

class MediaModel;
class PortalPaste;

/** What the overlay talks to: open/close state, the chosen folder, and the pick-and-paste action. */
class Picker : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool open READ isOpen NOTIFY openChanged)
    Q_PROPERTY(QString directory READ directory WRITE setDirectory NOTIFY directoryChanged)
    Q_PROPERTY(QString notice READ notice NOTIFY noticeChanged)

public:
    explicit Picker(MediaModel *model, QObject *parent = nullptr);

    bool isOpen() const;
    QString directory() const;
    void setDirectory(const QString &directory);
    /** The last problem worth telling the user about; empty when there is none. */
    QString notice() const;

    void show();
    Q_INVOKABLE void dismiss();
    /** Copies the item at @p row, closes the overlay and pastes into the window behind it. */
    Q_INVOKABLE void choose(int row, bool asFile);
    Q_INVOKABLE void browseForDirectory();

Q_SIGNALS:
    void openChanged();
    void directoryChanged();
    void noticeChanged();

private:
    void setOpen(bool open);
    void setNotice(const QString &notice);

    MediaModel *m_model;
    PortalPaste *m_paste;
    bool m_open = false;
    QString m_notice;
};
