cmake_minimum_required(VERSION 3.21)

# Read single source of truth version from VERSION file (supports X.Y.Z and X.Y.Z-dev)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" MEMIPLAYER_RAW_VERSION)
string(STRIP "${MEMIPLAYER_RAW_VERSION}" MEMIPLAYER_FULL_VERSION)
string(REGEX MATCH "^[0-9]+\\.[0-9]+\\.[0-9]+" MEMIPLAYER_NUMERIC_VERSION "${MEMIPLAYER_FULL_VERSION}")
if(NOT MEMIPLAYER_NUMERIC_VERSION)
    set(MEMIPLAYER_NUMERIC_VERSION "1.0.0")
endif()

project(MeMiPlayer
    VERSION ${MEMIPLAYER_NUMERIC_VERSION}
    DESCRIPTION "Lightweight, fast cross-platform universal media player powered by Qt 6 and libmpv"
    LANGUAGES CXX
)

execute_process(
    COMMAND git rev-parse HEAD
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    OUTPUT_VARIABLE MEMIPLAYER_BUILD_COMMIT
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)
if(NOT MEMIPLAYER_BUILD_COMMIT)
    set(MEMIPLAYER_BUILD_COMMIT "unknown")
endif()

if(MEMIPLAYER_FULL_VERSION MATCHES "-dev$")
    set(MEMIPLAYER_BUILD_CHANNEL "dev")
else()
    set(MEMIPLAYER_BUILD_CHANNEL "stable")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(MEMIPLAYER_BUILD_TESTS "Build MeMiPlayer unit tests" ON)
option(MEMIPLAYER_ENABLE_WARNINGS "Enable strict compiler warnings" ON)
option(MEMIPLAYER_ENABLE_SANITIZERS "Enable ASan/UBSan on non-MSVC debug builds" OFF)

find_package(Qt6 6.4 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    OpenGLWidgets
    Network
    Svg
)

if(UNIX AND NOT APPLE)
    find_package(Qt6 6.4 QUIET COMPONENTS DBus)
endif()

if(MEMIPLAYER_BUILD_TESTS)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Test)
    enable_testing()
endif()

qt_standard_project_setup()

# libmpv discovery (pkg-config on Linux; direct include/library paths on Windows/macOS)
if(UNIX AND NOT APPLE)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(MPV QUIET IMPORTED_TARGET GLOBAL mpv)
    endif()
endif()

if(NOT TARGET PkgConfig::MPV)
    find_path(MPV_INCLUDE_DIR NAMES mpv/client.h
        HINTS
            $ENV{MPV_DIR}/include
            ${MPV_DIR}/include
            ${CMAKE_PREFIX_PATH}/include
            /opt/homebrew/opt/mpv/include
            /opt/homebrew/include
            /usr/local/opt/mpv/include
            /usr/local/include
    )
    find_library(MPV_LIBRARY NAMES mpv libmpv mpv-2
        HINTS
            $ENV{MPV_DIR}/lib
            ${MPV_DIR}/lib
            ${CMAKE_PREFIX_PATH}/lib
            /opt/homebrew/opt/mpv/lib
            /opt/homebrew/lib
            /usr/local/opt/mpv/lib
            /usr/local/lib
    )
    if(NOT MPV_INCLUDE_DIR OR NOT MPV_LIBRARY)
        message(FATAL_ERROR "libmpv development headers and library not found. Set MPV_DIR or CMAKE_PREFIX_PATH.")
    endif()
    add_library(MeMiPlayer::Mpv UNKNOWN IMPORTED GLOBAL)
    set_target_properties(MeMiPlayer::Mpv PROPERTIES
        IMPORTED_LOCATION "${MPV_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${MPV_INCLUDE_DIR}"
    )
    set(MEMIPLAYER_MPV_TARGET MeMiPlayer::Mpv)
    message(STATUS "MeMiPlayer libmpv: ${MPV_LIBRARY} (headers: ${MPV_INCLUDE_DIR})")
else()
    set(MEMIPLAYER_MPV_TARGET PkgConfig::MPV)
endif()

# Core non-UI library (reused by both the application and unit tests)
qt_add_library(memiplayer_core STATIC
    src/engine/IPlayerEngine.h
    src/engine/MpvPlayerEngine.h
    src/engine/MpvPlayerEngine.cpp
    src/engine/FramePreviewer.h
    src/engine/FramePreviewer.cpp
    src/engine/MediaConverter.h
    src/engine/MediaConverter.cpp
    src/engine/AudioSpectrumExtractor.h
    src/engine/AudioSpectrumExtractor.cpp
    src/playlist/MediaItem.h
    src/playlist/PlaylistParser.h
    src/playlist/PlaylistParser.cpp
    src/playlist/PlaylistModel.h
    src/playlist/PlaylistModel.cpp
    src/playlist/PlaylistManager.h
    src/playlist/PlaylistManager.cpp
    src/settings/AppSettings.h
    src/settings/AppSettings.cpp
    src/settings/AppUpdater.h
    src/settings/AppUpdater.cpp
    src/settings/ResumeHistoryStore.h
    src/settings/ResumeHistoryStore.cpp
    src/settings/ShortcutManager.h
    src/settings/ShortcutManager.cpp
    src/settings/I18nManager.h
    src/settings/I18nManager.cpp
    src/settings/ThemeManager.h
    src/settings/ThemeManager.cpp
    src/platform/MediaSessionBridge.h
    src/platform/MediaSessionBridge.cpp
    src/platform/MediaSessionMpris_p.h
    src/app/CliParser.h
    src/app/CliParser.cpp
    src/app/SourcePrivacy.h
)
if(APPLE)
    enable_language(OBJCXX)
    target_sources(memiplayer_core PRIVATE src/platform/MediaSessionBridgeMac.mm)
endif()
add_library(MemiPlayer::Core ALIAS memiplayer_core)

qt_add_resources(memiplayer_core "memiplayer_i18n"
    PREFIX "/i18n"
    BASE "resources/i18n"
    FILES
        resources/i18n/en.json
        resources/i18n/pl.json
)

target_include_directories(memiplayer_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_compile_definitions(memiplayer_core PUBLIC
    MEMIPLAYER_VERSION_STR="${MEMIPLAYER_FULL_VERSION}"
    MEMIPLAYER_BUILD_COMMIT="${MEMIPLAYER_BUILD_COMMIT}"
    MEMIPLAYER_BUILD_CHANNEL="${MEMIPLAYER_BUILD_CHANNEL}"
    MEMIPLAYER_APP_NAME="MeMiPlayer"
    MEMIPLAYER_ORG_NAME="MeMiPlayer"
)
target_link_libraries(memiplayer_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::Svg
    ${MEMIPLAYER_MPV_TARGET}
)
if(TARGET Qt6::DBus)
    target_link_libraries(memiplayer_core PUBLIC Qt6::DBus)
    target_compile_definitions(memiplayer_core PUBLIC MEMIPLAYER_HAS_DBUS=1)
endif()
if(MPV_LIBRARY_DIRS)
    target_link_directories(memiplayer_core PUBLIC ${MPV_LIBRARY_DIRS})
endif()
if(APPLE)
    target_link_libraries(memiplayer_core PUBLIC "-framework MediaPlayer" "-framework Foundation")
endif()

if(MEMIPLAYER_ENABLE_WARNINGS)
    target_compile_options(memiplayer_core PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive->
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
    )
endif()

if(MEMIPLAYER_ENABLE_SANITIZERS AND NOT MSVC)
    target_compile_options(memiplayer_core PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(memiplayer_core PUBLIC -fsanitize=address,undefined)
endif()

# Desktop executable
set(MEMIPLAYER_APP_SOURCES
    src/app/main.cpp
    src/engine/VideoWidget.h
    src/engine/VideoWidget.cpp
    src/ui/AudioVisualizerWidget.h
    src/ui/AudioVisualizerWidget.cpp
    src/ui/SeekPreviewSlider.h
    src/ui/SeekPreviewSlider.cpp
    src/ui/UiIcons.h
    src/ui/UiIcons.cpp
    src/ui/PlayerControlsBar.h
    src/ui/PlayerControlsBar.cpp
    src/ui/PlaylistPanel.h
    src/ui/PlaylistPanel.cpp
    src/ui/LibraryDialog.h
    src/ui/LibraryDialog.cpp
    src/ui/CastV2Protocol.h
    src/ui/DlnaCastController.h
    src/ui/DlnaCastController.cpp
    src/ui/DlnaCastDialog.h
    src/ui/DlnaCastDialog.cpp
    src/ui/EqualizerDialog.h
    src/ui/EqualizerDialog.cpp
    src/ui/VideoEffectsDialog.h
    src/ui/VideoEffectsDialog.cpp
    src/ui/SubtitleSettingsDialog.h
    src/ui/SubtitleSettingsDialog.cpp
    src/ui/OpenUrlDialog.h
    src/ui/OpenUrlDialog.cpp
    src/ui/RemoteMediaDialog.h
    src/ui/RemoteMediaDialog.cpp
    src/ui/YouTubeSearchDialog.h
    src/ui/YouTubeSearchDialog.cpp
    src/ui/ConvertDialog.h
    src/ui/ConvertDialog.cpp
    src/ui/SettingsDialog.h
    src/ui/SettingsDialog.cpp
    src/ui/AboutDialog.h
    src/ui/AboutDialog.cpp
    src/ui/FormatsDialog.h
    src/ui/FormatsDialog.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
)

if(WIN32)
    qt_add_executable(memiplayer WIN32 ${MEMIPLAYER_APP_SOURCES})
elseif(APPLE)
    qt_add_executable(memiplayer MACOSX_BUNDLE ${MEMIPLAYER_APP_SOURCES})
    set_target_properties(memiplayer PROPERTIES
        MACOSX_BUNDLE_BUNDLE_NAME "MeMiPlayer"
        MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.dasletztekemonomimi.memiplayer"
        MACOSX_BUNDLE_BUNDLE_VERSION "${MEMIPLAYER_NUMERIC_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${MEMIPLAYER_NUMERIC_VERSION}"
    )
else()
    qt_add_executable(memiplayer ${MEMIPLAYER_APP_SOURCES})
endif()

qt_add_resources(memiplayer "memiplayer_resources"
    PREFIX "/"
    BASE "resources"
    FILES
        resources/icons/memiplayer.svg
        resources/icons/memiplayer_lineout.svg
        resources/icons/memiplayer_glow.png
)

qt_add_resources(memiplayer "memiplayer_changelog"
    PREFIX "/"
    BASE "data"
    FILES data/changelog.json
)

target_link_libraries(memiplayer PRIVATE
    MemiPlayer::Core
    Qt6::OpenGLWidgets
)

if(MEMIPLAYER_ENABLE_WARNINGS)
    target_compile_options(memiplayer PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive->
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
    )
endif()

# Install rules (Linux AppImage / system / CPack)
if(UNIX AND NOT APPLE)
    install(TARGETS memiplayer RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES packaging/memiplayer.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES resources/icons/memiplayer.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
elseif(WIN32)
    install(TARGETS memiplayer RUNTIME DESTINATION .)
elseif(APPLE)
    install(TARGETS memiplayer BUNDLE DESTINATION .)
endif()

# Unit tests
if(MEMIPLAYER_BUILD_TESTS)
    function(add_memiplayer_test TEST_NAME TEST_SRC)
        qt_add_executable(${TEST_NAME} ${TEST_SRC})
        target_link_libraries(${TEST_NAME} PRIVATE MemiPlayer::Core Qt6::Test)
        target_compile_definitions(${TEST_NAME} PRIVATE
            MEMIPLAYER_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
        )
        if(MEMIPLAYER_ENABLE_WARNINGS AND NOT MSVC)
            target_compile_options(${TEST_NAME} PRIVATE -Wall -Wextra -Wpedantic)
        endif()
        add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
        set_tests_properties(${TEST_NAME} PROPERTIES
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        )
    endfunction()

    add_memiplayer_test(test_playlist_parser tests/test_playlist_parser.cpp)
    add_memiplayer_test(test_playlist_manager tests/test_playlist_manager.cpp)
    add_memiplayer_test(test_settings_resume tests/test_settings_resume.cpp)
    add_memiplayer_test(test_cli_i18n tests/test_cli_i18n.cpp)
    add_memiplayer_test(test_cast_protocol tests/test_cast_protocol.cpp)
endif()

# Packaging (CPack)
set(CPACK_PACKAGE_NAME "MeMiPlayer")
set(CPACK_PACKAGE_VENDOR "MeMiPlayer Contributors")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Universal cross-platform media player powered by Qt 6 and libmpv")
set(CPACK_PACKAGE_VERSION "${MEMIPLAYER_NUMERIC_VERSION}")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_PACKAGE_CONTACT "mimi_github@proton.me")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "MeMiPlayer Contributors <mimi_github@proton.me>")
set(CPACK_DEBIAN_PACKAGE_SECTION "video")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
include(CPack)
