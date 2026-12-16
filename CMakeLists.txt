cmake_minimum_required(VERSION 3.22)
project(memepick VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(ECM 6.0 REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
include(KDEInstallDirs)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Widgets Qml Quick QuickControls2 DBus Concurrent Network Test QuickTest)
find_package(KF6 6.0 REQUIRED COMPONENTS CoreAddons Config DBusAddons FileMetaData KIO)

# KWin's typing protocol, for pasting without the desktop portal.
find_package(Wayland REQUIRED COMPONENTS Client Server)
find_package(WaylandScanner REQUIRED)
find_package(PlasmaWaylandProtocols REQUIRED)
set(FAKE_INPUT_PROTOCOL ${PLASMA_WAYLAND_PROTOCOLS_DIR}/fake-input.xml)

# Used only from QML, so there is nothing to link against, but a missing module should fail at
# configure time rather than at first launch.
include(ECMFindQmlModule)
ecm_find_qmlmodule(org.kde.kirigami REQUIRED)
ecm_find_qmlmodule(org.kde.layershell REQUIRED)
ecm_find_qmlmodule(QtQuick.Effects REQUIRED)
ecm_find_qmlmodule(QtMultimedia REQUIRED)
ecm_find_qmlmodule(Qt.labs.qmlmodels REQUIRED)
ecm_find_qmlmodule(QtQuick.Dialogs REQUIRED)
qt_standard_project_setup(REQUIRES 6.8)

add_compile_options(-Wall -Wextra -Wpedantic)

add_library(memepickcore STATIC
    src/mediaindex.cpp
    src/directorywatch.cpp
    src/fuzzyrank.cpp
    src/clipboardpayload.cpp
    src/emojidict.cpp
    src/favorites.cpp
    src/giffetcher.cpp
    src/gifpaste.cpp
    src/klipy.cpp
    src/kwinpaste.cpp
    src/logging.cpp
    src/networkfailure.cpp
    src/observedmimedata.cpp
    src/pastemethod.cpp
    src/paster.cpp
    src/portalpaste.cpp
    src/previewgeometry.cpp
    src/releasewait.cpp
    src/requestbudget.cpp
    src/searchsettle.cpp
)
target_include_directories(memepickcore PUBLIC src PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(memepickcore PUBLIC Qt6::Gui Qt6::DBus Qt6::Network KF6::CoreAddons PRIVATE KF6::FileMetaData Wayland::Client)
ecm_add_wayland_client_protocol(memepickcore PROTOCOL ${FAKE_INPUT_PROTOCOL} BASENAME fake-input PRIVATE_CODE)

add_subdirectory(src)

include(CTest)
if(BUILD_TESTING)
    add_executable(test_core tests/test_core.cpp)
    target_link_libraries(test_core PRIVATE memepickcore Qt6::Test KF6::FileMetaData)
    add_test(NAME core COMMAND test_core)
    set_tests_properties(core PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    add_executable(test_preview tests/test_preview.cpp)
    target_link_libraries(test_preview PRIVATE memepickcore Qt6::Test)
    add_test(NAME preview COMMAND test_preview)
    set_tests_properties(preview PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # On a private bus with a stand-in portal, so a run never types into the desktop it runs on.
    find_program(DBUS_RUN_SESSION dbus-run-session REQUIRED)
    set(ON_PRIVATE_BUS ${DBUS_RUN_SESSION} --config-file=${CMAKE_CURRENT_SOURCE_DIR}/tests/session-bus.conf --)
    add_executable(test_portalpaste tests/test_portalpaste.cpp tests/fakeportal.h)
    target_link_libraries(test_portalpaste PRIVATE memepickcore Qt6::Test)
    add_test(NAME portalpaste COMMAND ${ON_PRIVATE_BUS} $<TARGET_FILE:test_portalpaste>)

    # Plus a stand-in KWin. Only the header is generated: the protocol's code is in memepickcore.
    set(FAKE_INPUT_SERVER_HEADER ${CMAKE_CURRENT_BINARY_DIR}/wayland-fake-input-server-protocol.h)
    add_custom_command(OUTPUT ${FAKE_INPUT_SERVER_HEADER}
        COMMAND Wayland::Scanner server-header ${FAKE_INPUT_PROTOCOL} ${FAKE_INPUT_SERVER_HEADER}
        DEPENDS ${FAKE_INPUT_PROTOCOL} VERBATIM)
    add_executable(test_paster tests/test_paster.cpp tests/fakeportal.h tests/fakekwin.h ${FAKE_INPUT_SERVER_HEADER})
    target_include_directories(test_paster PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
    target_link_libraries(test_paster PRIVATE memepickcore Qt6::Test Wayland::Server)
    add_test(NAME paster COMMAND ${ON_PRIVATE_BUS} $<TARGET_FILE:test_paster>)

    # Runs every tests/qml/tst_*.qml against the QML in src, read from the source tree.
    ecm_find_qmlmodule(QtTest REQUIRED)
    add_executable(test_qml tests/test_qml.cpp)
    target_compile_definitions(test_qml PRIVATE QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/qml")
    target_link_libraries(test_qml PRIVATE memepickcore Qt6::Qml Qt6::QuickTest)
    add_test(NAME qml COMMAND test_qml)
    set_tests_properties(qml PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
