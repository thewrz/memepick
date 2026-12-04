#include "networkfailure.h"

#include <QNetworkReply>
#include <QNetworkRequest>

QString NetworkFailure::describe(const QNetworkReply *reply)
{
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status != 0) {
        return QStringLiteral("HTTP %1").arg(status);
    }
    return reply->error() == QNetworkReply::OperationCanceledError ? QStringLiteral("the request timed out")
                                                                   : QStringLiteral("network error %1").arg(int(reply->error()));
}
