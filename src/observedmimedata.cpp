#include "observedmimedata.h"

QVariant ObservedMimeData::retrieveData(const QString &format, QMetaType type) const
{
    Q_EMIT requested(format);
    return QMimeData::retrieveData(format, type);
}
