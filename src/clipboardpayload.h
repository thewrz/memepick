#pragma once

#include "mediaitem.h"
#include "observedmimedata.h"

#include <memory>

namespace ClipboardPayload
{
enum class Form {
    /** Image data for stills, a file reference for everything else. */
    Auto,
    /** Always a file reference, so the receiver gets the original bytes. */
    File,
};

/** Clipboard contents for @p item. A still that cannot be decoded falls back to a file reference. */
std::unique_ptr<ObservedMimeData> build(const MediaItem &item, Form form);
/** Clipboard contents that are just @p text: an emoji, or a link. */
std::unique_ptr<ObservedMimeData> text(const QString &text);
}
