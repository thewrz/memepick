#include "kwinpaste.h"

#include "logging.h"

#include <algorithm>
#include <cstring>
#include <memory>
#include <utility>

#include <linux/input-event-codes.h>
#include <wayland-client.h>

#include "wayland-fake-input-client-protocol.h"

namespace
{
struct DisplayCloser {
    void operator()(wl_display *display) const
    {
        wl_display_disconnect(display);
    }
};

/** A connection to the compositor of our own, and its typing protocol when it offers that. */
struct Connection {
    std::unique_ptr<wl_display, DisplayCloser> display;
    /** Freed along with the display. */
    org_kde_kwin_fake_input *input = nullptr;
};

void bindFakeInput(void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t version)
{
    if (std::strcmp(interface, org_kde_kwin_fake_input_interface.name) != 0 || version < ORG_KDE_KWIN_FAKE_INPUT_KEYBOARD_KEY_SINCE_VERSION) {
        return;
    }
    const uint32_t supported = std::min<uint32_t>(version, ORG_KDE_KWIN_FAKE_INPUT_DESTROY_SINCE_VERSION);
    auto **input = static_cast<org_kde_kwin_fake_input **>(data);
    *input = static_cast<org_kde_kwin_fake_input *>(wl_registry_bind(registry, name, &org_kde_kwin_fake_input_interface, supported));
}

void ignoreRemoval(void *, wl_registry *, uint32_t)
{
}

Connection connectToKWin()
{
    Connection connection{std::unique_ptr<wl_display, DisplayCloser>(wl_display_connect(nullptr))};
    if (!connection.display) {
        return connection;
    }
    static constexpr wl_registry_listener listener{bindFakeInput, ignoreRemoval};
    wl_registry_add_listener(wl_display_get_registry(connection.display.get()), &listener, &connection.input);
    wl_display_roundtrip(connection.display.get());
    return connection;
}
}

bool KWinPaste::isAvailable()
{
    return connectToKWin().input != nullptr;
}

KWinPaste::Result KWinPaste::sendCtrlV()
{
    const Connection connection = connectToKWin();
    if (!connection.input) {
        return Result::Unavailable;
    }
    org_kde_kwin_fake_input_authenticate(connection.input, "Memepick", "Paste the picked item");
    // Evdev key codes are positional: this is the physical Ctrl and the key in the QWERTY "V" spot.
    static constexpr std::pair<uint32_t, uint32_t> strokes[] = {
        {KEY_LEFTCTRL, WL_KEYBOARD_KEY_STATE_PRESSED},
        {KEY_V, WL_KEYBOARD_KEY_STATE_PRESSED},
        {KEY_V, WL_KEYBOARD_KEY_STATE_RELEASED},
        {KEY_LEFTCTRL, WL_KEYBOARD_KEY_STATE_RELEASED},
    };
    for (const auto &[key, state] : strokes) {
        org_kde_kwin_fake_input_keyboard_key(connection.input, key, state);
    }
    // Only an answer shows that KWin has handled the keys; they are not acknowledged one by one.
    if (wl_display_roundtrip(connection.display.get()) < 0) {
        return Result::Failed;
    }
    qCInfo(lcPaste) << "Ctrl+V sent through KWin";
    return Result::Sent;
}
