#include "pastemethod.h"

QString pasteMethodName(PasteMethod method)
{
    switch (method) {
    case PasteMethod::Portal:
        return QStringLiteral("portal");
    case PasteMethod::Manual:
        return QStringLiteral("manual");
    case PasteMethod::KWin:
        break;
    }
    return QStringLiteral("kwin");
}

PasteMethod pasteMethodFromName(const QString &name)
{
    for (const PasteMethod method : {PasteMethod::Portal, PasteMethod::Manual}) {
        if (name == pasteMethodName(method)) {
            return method;
        }
    }
    return PasteMethod::KWin;
}
