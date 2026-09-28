cmake_minimum_required(VERSION 3.16)
project(Smartripper_Neo VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
# 1. Quick hier explizit hinzufügen
find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Core Gui Widgets Sql)

qt_standard_project_setup(REQUIRES 6.10)

pkg_check_modules(DVDREAD REQUIRED dvdread)

# 1. Alle C++ Quellen und Header zentral im Haupt-Target definieren (inkl. WindowController)
qt_add_executable(appSmartripper_Neo
    src/cpp/main.cpp
    src/cpp/DriveManager.cpp
    src/header/DriveManager.h
    src/header/RipManager.h
    src/cpp/RipManager.cpp
    src/header/TitleTreeModel.h
    src/cpp/TitleTreeModel.cpp
    src/header/ChapterModel.h
    src/cpp/ChapterModel.cpp
    src/header/LanguageUtils.h
    src/header/DvdAnalyzer.h
    src/cpp/DvdAnalyzer.cpp
    src/header/StreamFilterManager.h
    src/cpp/StreamFilterManager.cpp
    src/header/CombinedStreamModel.h
    src/cpp/CombinedStreamModel.cpp
    src/header/CombinedStreamItem.h
    src/header/SettingsManager.h
    src/cpp/SettingsManager.cpp
    src/header/WindowController.h    # <--- Hierher verschoben
    src/cpp/WindowController.cpp     # <--- Hierher verschoben
)

# 2. Qt QML-Modul (NUR für QML-Dateien, Ressourcen und zugehörige QML-integrierte C++ Klassen)
qt_add_qml_module(appSmartripper_Neo
    URI Smartripper_Neo
    QML_FILES
        src/qml/Main.qml
        src/qml/panels/SourcePanel.qml
        src/qml/panels/ButtonbarPanel.qml
        src/qml/panels/ConsolePanel.qml
        src/qml/panels/TargetPanel.qml
        src/qml/panels/TestPanel.qml
        src/qml/panels/ProgressPanel.qml
        src/qml/panels/WorkerPanel.qml
        src/qml/dialogs/DriveSelectDialog.qml
        src/qml/dialogs/FilterChooseDialog.qml
        src/qml/dialogs/SettingsDialog.qml
        src/qml/dialogs/SettingEditDialog.qml
        src/qml/dialogs/CodecChooseDialog.qml
        src/qml/controls/TronTabControl.qml
        src/qml/themes/TronTheme.qml
    RESOURCES
        Projekt_Checkliste.txt
        RESOURCES src/qml/themes/qmldir
        SOURCES src/cpp/CodecManager.cpp
        SOURCES src/header/CodecManager.h
        SOURCES src/cpp/DvdReader.cpp
        SOURCES src/header/DvdReader.h
        SOURCES src/header/Backend.h
        SOURCES src/cpp/Backend.cpp
        SOURCES src/header/FilterManager.h
        SOURCES src/cpp/FilterManager.cpp
)

target_include_directories(appSmartripper_Neo PRIVATE
    src/header
    src/cpp
    ${DVDREAD_INCLUDE_DIRS}
)

set_target_properties(appSmartripper_Neo PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appSmartripper_Neo PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick       # <--- 2. Qt6::Quick hier verlinken
    Qt6::Widgets
    Qt6::Sql
    ${DVDREAD_LIBRARIES}
)

# Kopiert die settings.db direkt neben das Executable
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/assets/database/settings.db
     DESTINATION ${CMAKE_BINARY_DIR}
)

install(TARGETS appSmartripper_Neo
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)