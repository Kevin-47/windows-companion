cmake_minimum_required(VERSION 3.16)

project(windows-companion VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
)

file(GLOB QHOTKEY_SOURCES
    "lib/QHotkey/qhotkey.h"
    "lib/QHotkey/qhotkey.cpp"
    "lib/QHotkey/qhotkey_p.h"
)

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    file(GLOB QHOTKEY_SOURCES ${QHOTKEY_SOURCES}
        "lib/QHotkey/qhotkey_win.h"
        "lib/QHotkey/qhotkey_win.cpp"
    )
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin") # Darwin is the name for macOS
    file(GLOB QHOTKEY_SOURCES ${QHOTKEY_SOURCES}
        "lib/QHotkey/qhotkey_mac.h"
        "lib/QHotkey/qhotkey_mac.mm" # Note: .mm, not .cpp
    )
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    file(GLOB QHOTKEY_SOURCES ${QHOTKEY_SOURCES}
        "lib/QHotkey/qhotkey_x11.h"
        "lib/QHotkey/qhotkey_x11.cpp"
    )
endif()

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Widgets Network HttpServer WebSockets Svg Sql)
    qt_add_executable(windows-companion
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        ${QHOTKEY_SOURCES}
        lib/qrcodegen/qrcodegen.hpp
        lib/qrcodegen/qrcodegen.cpp
        src/modules/MacroManager/macromanager.h src/modules/MacroManager/macromanager.cpp
        src/core/AppController/appcontroller.h src/core/AppController/appcontroller.cpp
        resources.qrc
        src/core/Actions/action.h
        src/core/Actions/openappaction.h src/core/Actions/openappaction.cpp
        src/modules/MacroManager/macro.h src/modules/MacroManager/macro.cpp
        src/modules/moduleinfo.h
        src/modules/modulemanager.h src/modules/modulemanager.cpp
        src/core/AI/aimanager.h src/core/AI/aimanager.cpp
        src/modules/MacroManager/aigeneratordialog.h
        src/modules/MacroManager/aigeneratordialog.cpp
        src/modules/MacroManager/aigeneratordialog.ui
        src/core/Utils/appdiscoverymanager.h src/core/Utils/appdiscoverymanager.cpp
        src/core/Utils/securestorage.h src/core/Utils/securestorage.cpp
        src/modules/MacroManager/macromanagerwidget.h src/modules/MacroManager/macromanagerwidget.cpp src/modules/MacroManager/macromanagerwidget.ui
        src/modules/MacroManager/addactiondialog.h src/modules/MacroManager/addactiondialog.cpp src/modules/MacroManager/addactiondialog.ui
        src/core/Actions/openurlaction.h src/core/Actions/openurlaction.cpp
        src/core/Actions/typekeystrokeaction.h src/core/Actions/typekeystrokeaction.cpp
        src/core/HotkeyManager/hotkeymanager.h src/core/HotkeyManager/hotkeymanager.cpp
        src/core/HotkeyManager/hotkeyrecorder.h src/core/HotkeyManager/hotkeyrecorder.cpp
        src/ui/welcomewidget.h
        src/ui/welcomewidget.cpp
        src/ui/welcomewidget.ui
        src/modules/FileShare/filesharemanager.h
        src/modules/FileShare/filesharemanager.cpp
        src/modules/FileShare/filesharewidget.h
        src/modules/FileShare/filesharewidget.cpp
        src/modules/FileShare/filesharewidget.ui
        src/core/LocalShareServer/localshareserver.h src/core/LocalShareServer/localshareserver.cpp
        src/modules/ClipboardSync/clipboardsyncmanager.h
        src/modules/ClipboardSync/clipboardsyncmanager.cpp
        src/modules/ClipboardSync/clipboardhistorystore.h
        src/modules/ClipboardSync/clipboardhistorystore.cpp
        src/modules/ClipboardSync/clipboardsyncwidget.h
        src/modules/ClipboardSync/clipboardsyncwidget.cpp
        src/modules/ClipboardSync/clipboardsyncwidget.ui
        src/modules/WindowTools/windowmanager.h
        src/modules/WindowTools/windowmanager.cpp
        src/modules/WindowTools/windowtoolswidget.h
        src/modules/WindowTools/windowtoolswidget.cpp
        src/modules/TextExpander/textexpandermanager.h
        src/modules/TextExpander/textexpandermanager.cpp
        src/modules/TextExpander/textexpanderwidget.h
        src/modules/TextExpander/textexpanderwidget.cpp
        src/modules/ScreenTools/screentoolmanager.h
        src/modules/ScreenTools/screentoolmanager.cpp
        src/modules/ScreenTools/screentoolswidget.h
        src/modules/ScreenTools/screentoolswidget.cpp
        src/core/Actions/openvscodefolderaction.cpp src/core/Actions/openvscodefolderaction.h
        src/core/Actions/openfolderaction.h src/core/Actions/openfolderaction.cpp
        src/core/Actions/runcommandaction.h src/core/Actions/runcommandaction.cpp
        src/core/Actions/delayaction.h src/core/Actions/delayaction.cpp
        src/core/Actions/macrovariables.h src/core/Actions/macrovariables.cpp
        src/core/Actions/ifapprunningaction.h src/core/Actions/ifapprunningaction.cpp
        src/core/Actions/loopaction.h src/core/Actions/loopaction.cpp
        src/core/Actions/clipboardvariableaction.h src/core/Actions/clipboardvariableaction.cpp
        src/core/Actions/runscriptaction.h src/core/Actions/runscriptaction.cpp
        src/core/Actions/actionregistry.cpp src/core/Actions/actionregistry.h
        src/modules/MacroManager/macrorecorder.h src/modules/MacroManager/macrorecorder.cpp
        src/ui/quicklauncher.h src/ui/quicklauncher.cpp
        src/ui/settingswidget.h
        src/ui/settingswidget.cpp
        src/ui/settingswidget.ui
    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET windows-companion APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(windows-companion SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(windows-companion
            ${PROJECT_SOURCES}
        )
    endif()
endif()

target_include_directories(windows-companion PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/lib/QHotkey"
    "${CMAKE_CURRENT_SOURCE_DIR}/lib/qrcodegen"
)

target_link_libraries(windows-companion PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Network
    Qt${QT_VERSION_MAJOR}::HttpServer
    Qt${QT_VERSION_MAJOR}::WebSockets
    Qt${QT_VERSION_MAJOR}::Svg
    Qt${QT_VERSION_MAJOR}::Sql
)

if(WIN32)
    target_link_libraries(windows-companion PRIVATE crypt32)
endif()

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.windows-companion)
endif()
set_target_properties(windows-companion PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
include_directories("src/modules")
include_directories("src/core")
include_directories("src/ui")
install(TARGETS windows-companion
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(windows-companion)
endif()
