#pragma once

#include <QByteArray>
#include <QList>
#include <QTemporaryDir>

#include <atomic>
#include <future>
#include <mutex>
#include <thread>

#include <wayland-server.h>

#include "wayland-fake-input-server-protocol.h"

/**
 * Stands in for KWin: a Wayland display that offers its typing protocol and records the keys. It
 * runs on a thread of its own, since the code under test blocks until the compositor answers.
 */
class FakeKWin
{
public:
    enum class Typing {
        Offered,
        /** Another compositor, or a KWin that withholds the protocol from this app. */
        NotOffered,
    };

    explicit FakeKWin(Typing typing = Typing::Offered)
        : m_display(wl_display_create())
    {
        qputenv("XDG_RUNTIME_DIR", m_runtimeDirectory.path().toUtf8());
        qputenv("WAYLAND_DISPLAY", wl_display_add_socket_auto(m_display));
        if (typing == Typing::Offered) {
            wl_global_create(m_display, &org_kde_kwin_fake_input_interface, 5, this, &FakeKWin::bind);
        }
        // Ending a loop that has not started yet has no effect, so wait for its first turn.
        std::promise<void> running;
        wl_event_loop_add_idle(wl_display_get_event_loop(m_display), [](void *started) {
            static_cast<std::promise<void> *>(started)->set_value();
        }, &running);
        m_thread = std::thread([this] {
            wl_display_run(m_display);
        });
        running.get_future().wait();
    }

    ~FakeKWin()
    {
        wl_display_terminate(m_display);
        m_thread.join();
        wl_display_destroy_clients(m_display);
        wl_display_destroy(m_display);
        qunsetenv("WAYLAND_DISPLAY");
    }

    FakeKWin(const FakeKWin &) = delete;
    FakeKWin &operator=(const FakeKWin &) = delete;

    /** The key events accepted, as (evdev code, state). */
    QList<std::pair<int, uint>> keys() const
    {
        const std::lock_guard lock(m_mutex);
        return m_keys;
    }

private:
    static FakeKWin *self(wl_resource *resource)
    {
        return static_cast<FakeKWin *>(wl_resource_get_user_data(resource));
    }

    static void bind(wl_client *client, void *data, uint32_t version, uint32_t id)
    {
        static const struct org_kde_kwin_fake_input_interface requests = [] {
            struct org_kde_kwin_fake_input_interface handlers = {};
            handlers.authenticate = [](wl_client *, wl_resource *resource, const char *, const char *) {
                self(resource)->m_authenticated = true;
            };
            handlers.keyboard_key = [](wl_client *, wl_resource *resource, uint32_t key, uint32_t state) {
                self(resource)->record(int(key), state);
            };
            handlers.destroy = [](wl_client *, wl_resource *resource) {
                wl_resource_destroy(resource);
            };
            return handlers;
        }();
        static_cast<FakeKWin *>(data)->m_authenticated = false;
        wl_resource *resource = wl_resource_create(client, &org_kde_kwin_fake_input_interface, int(version), id);
        wl_resource_set_implementation(resource, &requests, data, nullptr);
    }

    /** Like KWin, drops what comes from an app that has not introduced itself. */
    void record(int key, uint state)
    {
        const std::lock_guard lock(m_mutex);
        if (m_authenticated) {
            m_keys.append({key, state});
        }
    }

    QTemporaryDir m_runtimeDirectory;
    wl_display *m_display;
    std::thread m_thread;
    mutable std::mutex m_mutex;
    std::atomic_bool m_authenticated = false;
    QList<std::pair<int, uint>> m_keys;
};
