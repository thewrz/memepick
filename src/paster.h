#pragma once

#include "pastemethod.h"

#include <QObject>

class PortalPaste;

/** Pastes into the focused window by the method the user chose. */
class Paster : public QObject
{
    Q_OBJECT

public:
    Paster(PasteMethod method, const QString &restoreToken, QObject *parent = nullptr);

    PasteMethod method() const;
    /** Switches method, opening or closing the portal session to match. */
    void setMethod(PasteMethod method);
    /** Gets the portal's permission ahead of time if the method needs it, so it never interrupts a paste. */
    void prepare();
    void paste();

Q_SIGNALS:
    void restoreTokenChanged(const QString &token);
    void failed(const QString &reason);

private:
    bool needsPortal() const;

    PasteMethod m_method;
    PortalPaste *m_portal;
};
