#pragma once

#include <QString>

class QNetworkReply;

namespace NetworkFailure
{
/**
 * What went wrong with a request, for logs and the UI. Never QNetworkReply::errorString(): it
 * quotes the request URL, and KLIPY's API URLs carry the key in their path.
 */
QString describe(const QNetworkReply *reply);
}
