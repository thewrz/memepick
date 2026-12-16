#include "paster.h"

#include "kwinpaste.h"
#include "logging.h"
#include "portalpaste.h"

Paster::Paster(PasteMethod method, const QString &restoreToken, QObject *parent)
    : QObject(parent)
    , m_method(method)
    , m_portal(new PortalPaste(restoreToken, this))
{
    connect(m_portal, &PortalPaste::restoreTokenChanged, this, &Paster::restoreTokenChanged);
    connect(m_portal, &PortalPaste::failed, this, &Paster::failed);
}

PasteMethod Paster::method() const
{
    return m_method;
}

void Paster::setMethod(PasteMethod method)
{
    if (method == m_method) {
        return;
    }
    qCInfo(lcPaste).noquote() << "paste method:" << pasteMethodName(m_method) << "->" << pasteMethodName(method);
    m_method = method;
    if (needsPortal()) {
        m_portal->prepare();
    } else {
        m_portal->release();
    }
}

void Paster::prepare()
{
    if (needsPortal()) {
        m_portal->prepare();
    }
}

void Paster::paste()
{
    switch (m_method) {
    case PasteMethod::Manual:
        qCInfo(lcPaste) << "copied only, as set; nothing is typed";
        return;
    case PasteMethod::Portal:
        m_portal->paste();
        return;
    case PasteMethod::KWin:
        break;
    }
    switch (KWinPaste::sendCtrlV()) {
    case KWinPaste::Result::Sent:
        // Left over if KWin was not available earlier.
        m_portal->release();
        return;
    case KWinPaste::Result::Unavailable:
        qCInfo(lcPaste) << "KWin does not offer typing here; using the portal";
        m_portal->paste();
        return;
    case KWinPaste::Result::Failed:
        qCWarning(lcPaste) << "KWin dropped the connection while typing";
        Q_EMIT failed(tr("KWin did not accept the keystroke"));
        return;
    }
}

bool Paster::needsPortal() const
{
    return m_method == PasteMethod::Portal || (m_method == PasteMethod::KWin && !KWinPaste::isAvailable());
}
