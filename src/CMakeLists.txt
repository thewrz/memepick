qt_add_executable(memepick
    emojimodel.cpp
    favoritesmodel.cpp
    gifmodel.cpp
    logging.cpp
    main.cpp
    mediamodel.cpp
    picker.cpp
    portalpaste.cpp
    settings.cpp
    thumbnailcache.cpp
    thumbnailprovider.cpp
)
qt_add_qml_module(memepick
    URI memepick
    # Import scanning only matters for static Qt; here it just warns about Kirigami's plugin targets.
    NO_IMPORT_SCAN
    QML_FILES
        Caption.qml
        EmojiGrid.qml
        EmojiTile.qml
        FavoritesGrid.qml
        GifGrid.qml
        Main.qml
        MediaGrid.qml
        MediaPreview.qml
        SettingsWindow.qml
        StarButton.qml
        VideoPreview.qml
        MediaTile.qml
)
# The QML module claims ${CMAKE_CURRENT_BINARY_DIR}/memepick as a directory, so the binary lives elsewhere.
set_target_properties(memepick PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
target_compile_definitions(memepick PRIVATE MEMEPICK_VERSION="${PROJECT_VERSION}")
target_link_libraries(memepick PRIVATE
    memepickcore
    Qt6::Widgets Qt6::Quick Qt6::QuickControls2 Qt6::DBus Qt6::Concurrent Qt6::Network
    KF6::ConfigCore KF6::DBusAddons KF6::KIOGui
)
install(TARGETS memepick RUNTIME DESTINATION ${KDE_INSTALL_BINDIR})

configure_file(../data/io.github.thewrz.memepick.desktop.in io.github.thewrz.memepick.desktop @ONLY)
configure_file(../data/io.github.thewrz.memepick.service.in io.github.thewrz.memepick.service @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/io.github.thewrz.memepick.desktop DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/io.github.thewrz.memepick.service DESTINATION ${KDE_INSTALL_DBUSSERVICEDIR})

# Starting at login keeps the index and thumbnails warm before the first shortcut press.
set(MEMEPICK_AUTOSTART_DIR ${KDE_INSTALL_FULL_AUTOSTARTDIR} CACHE PATH "Where the login autostart entry is installed")
configure_file(../data/io.github.thewrz.memepick.autostart.desktop.in io.github.thewrz.memepick.autostart.desktop @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/io.github.thewrz.memepick.autostart.desktop DESTINATION ${MEMEPICK_AUTOSTART_DIR})
install(FILES ../data/io.github.thewrz.memepick.metainfo.xml DESTINATION ${KDE_INSTALL_METAINFODIR})
