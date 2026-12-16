#!/bin/sh
# Installs what is needed to build, test and run memepick on the distributions CI covers.
# Run as root (or through sudo). Used by CI and by the README's build instructions.
set -eu

# shellcheck source=/dev/null
. /etc/os-release

case "$ID" in
arch | cachyos | endeavouros | manjaro)
    pacman -Syu --noconfirm --needed \
        base-devel cmake ninja extra-cmake-modules \
        qt6-base qt6-declarative qt6-multimedia \
        kcoreaddons kconfig kdbusaddons kio kfilemetadata \
        kirigami layer-shell-qt dbus \
        wayland plasma-wayland-protocols
    ;;
fedora)
    dnf install -y \
        gcc-c++ cmake ninja-build extra-cmake-modules \
        qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtmultimedia-devel \
        kf6-kcoreaddons-devel kf6-kconfig-devel kf6-kdbusaddons-devel kf6-kio-devel \
        kf6-kfilemetadata-devel kf6-kirigami layer-shell-qt dbus-daemon \
        wayland-devel 'cmake(PlasmaWaylandProtocols)'
    ;;
opensuse-tumbleweed)
    zypper --non-interactive install \
        gcc-c++ cmake ninja kf6-extra-cmake-modules \
        qt6-base-devel qt6-declarative-devel qt6-multimedia-devel qt6-concurrent-devel \
        qt6-widgets-devel qt6-dbus-devel qt6-network-devel qt6-test-devel qt6-quickcontrols2-devel \
        qt6-quicktest-devel \
        kf6-kcoreaddons-devel kf6-kconfig-devel kf6-kdbusaddons-devel kf6-kio-devel \
        kf6-kfilemetadata-devel kf6-kirigami-imports layer-shell-qt6-imports dbus-1-daemon \
        wayland-devel 'cmake(PlasmaWaylandProtocols)'
    ;;
debian | ubuntu)
    apt-get update
    DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        g++ cmake ninja-build extra-cmake-modules \
        qt6-base-dev qt6-declarative-dev qt6-multimedia-dev \
        libkf6coreaddons-dev libkf6config-dev libkf6dbusaddons-dev libkf6kio-dev \
        libkf6filemetadata-dev \
        qml6-module-org-kde-kirigami qml6-module-org-kde-layershell \
        qml6-module-qtquick-effects qml6-module-qtquick-dialogs qml6-module-qt-labs-qmlmodels \
        qml6-module-qtmultimedia qml6-module-qttest dbus-daemon \
        libwayland-dev plasma-wayland-protocols
    ;;
*)
    echo "install-build-deps.sh: no package list for '$ID' yet; see README for what is needed" >&2
    exit 1
    ;;
esac
