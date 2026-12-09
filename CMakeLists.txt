cmake_minimum_required(VERSION 3.16)
project(Smartripper_Neo VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
# 1. Quick und Concurrent hier explizit hinzufügen
find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Core Gui Widgets Sql Concurrent Network Test)

include(CTest)

qt_standard_project_setup(REQUIRES 6.10)

pkg_check_modules(DVDREAD REQUIRED dvdread)
pkg_check_modules(AVFILTER REQUIRED IMPORTED_TARGET libavfilter)

# 1. Alle C++ Quellen und Header zentral im Haupt-Target definieren (inkl. WindowController)
qt_add_executable(appSmartripper_Neo
    src/cpp/main.cpp
    src/cpp/DriveManager.cpp
    src/header/DriveManager.h
    src/header/RipManager.h
    src/cpp/RipManager.cpp
    src/header/LanguageUtils.h
    src/header/DvdAnalyzer.h
    src/cpp/DvdAnalyzer.cpp
    src/header/SettingsManager.h
    src/cpp/SettingsManager.cpp
    src/header/WindowController.h
    src/cpp/WindowController.cpp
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
        src/qml/dialogs/AppMessageDialog.qml
        src/qml/controls/TronTabControl.qml
        src/qml/themes/TronTheme.qml
    SOURCES
        src/cpp/CodecManager.cpp
        src/header/CodecManager.h
        src/cpp/DvdReader.cpp
        src/header/DvdReader.h
        src/cpp/DvdNativeValidation.cpp
        src/header/DvdNativeValidation.h
        src/header/Backend.h
        src/cpp/Backend.cpp
        src/header/FilterManager.h
        src/cpp/FilterManager.cpp
        src/header/MediaJobManager.h
        src/cpp/MediaJobManager.cpp
        src/header/MediaStreamData.h
        src/cpp/MediaStreamData.cpp
        src/header/MediaJob.h
        src/cpp/MediaJob.cpp
        src/header/TitleNode.h
        src/cpp/TitleNode.cpp
        src/header/TreeManager.h
        src/cpp/TreeManager.cpp


        src/header/StreamItem.h
        src/header/StreamManager.h
        src/cpp/StreamManager.cpp
        src/header/FilterItem.h
        src/header/ChapterItem.h
        src/cpp/metadata/MetadataTypes.h
        src/cpp/metadata/TmdbProvider.h
        src/cpp/metadata/BaseMetadataProvider.h
        src/cpp/metadata/TmdbProvider.cpp


        src/cpp/metadata/MetadataAggregator.h
        src/cpp/metadata/MetadataAggregator.cpp
    RESOURCES
        Projekt_Checkliste.txt
        src/qml/themes/qmldir
        src/qml/images/wifi_offline.png
        SOURCES src/cpp/metadata/OfdbProvider.h
        SOURCES src/cpp/metadata/OfdbProvider.cpp
        SOURCES src/cpp/metadata/AiMetadataProvider.h
        SOURCES src/cpp/metadata/AiMetadataProvider.cpp
        SOURCES src/cpp/system/SystemIntegration.h
        SOURCES src/cpp/system/LinuxSystemIntegration.h
        SOURCES src/cpp/system/LinuxSystemIntegration.cpp
        SOURCES src/cpp/system/CinnamonSystemIntegration.h
        SOURCES src/cpp/system/CinnamonSystemIntegration.cpp
        SOURCES src/cpp/system/SystemIntegration.cpp
        SOURCES src/cpp/system/SystemCommandRunner.h
        SOURCES src/cpp/system/QProcessSystemCommandRunner.h
        SOURCES src/cpp/system/QProcessSystemCommandRunner.cpp
        SOURCES src/cpp/system/AutomountOpenGuard.h
        SOURCES src/cpp/system/AutomountOpenGuard.cpp
        SOURCES src/cpp/system/WindowsSystemIntegration.h
        SOURCES src/cpp/system/WindowsSystemIntegration.cpp
        SOURCES src/cpp/system/KdeSystemIntegration.h
        SOURCES src/cpp/system/KdeSystemIntegration.cpp
        QML_FILES src/qml/controls/TronProgressBar.qml
        QML_FILES src/qml/dialogs/RipProgressDialog.qml
        QML_FILES src/qml/controls/TronGroupBox.qml
        QML_FILES src/qml/controls/TronTitleBar.qml
        QML_FILES src/qml/controls/TronDialog.qml
        QML_FILES src/qml/controls/TronButtonBar.qml
        SOURCES
        SOURCES src/header/DerWaechterImWasser.h
        SOURCES
        SOURCES src/cpp/DerWaechterImWasser.cpp
        SOURCES src/header/MediaDisc.h
        SOURCES src/cpp/MediaDisc.cpp
        SOURCES src/cpp/exceptions/SmartripperException.h
        SOURCES src/cpp/exceptions/CriticalDiscException.h
        SOURCES src/cpp/exceptions/CriticalHDDException.h
        SOURCES src/header/TranslatorManager.h
        SOURCES src/header/WorkspaceManager.h
        SOURCES src/cpp/WorkspaceManager.cpp
        SOURCES
        SOURCES
        SOURCES src/cpp/exceptions/InsufficientRightsException.h
        SOURCES src/header/MediaEpisodes.h
        SOURCES src/cpp/MediaEpisodes.cpp
        SOURCES src/header/DialogAction.h
        SOURCES src/header/AppMessageBoxHandler.h
        SOURCES src/cpp/AppMessageBoxHandler.cpp
        QML_FILES src/qml/controls/TronDualSessionButton.qml
        QML_FILES src/qml/dialogs/TronFileDialog.qml
        SOURCES src/cpp/metadata/ChapterDbProvider.h
        SOURCES src/cpp/metadata/ChapterDbProvider.cpp
        QML_FILES src/qml/controls/TronComboBox.qml
        QML_FILES src/qml/controls/TronTextBox.qml
        QML_FILES src/qml/controls/TronTreeView.qml
        SOURCES src/header/EpisodeTreeManager.h
        SOURCES src/cpp/EpisodeTreeManager.cpp
        QML_FILES src/qml/controls/TronListView.qml
        SOURCES
        SOURCES src/header/Strukturmanager.h
        SOURCES src/cpp/Strukturmanager.cpp
        SOURCES src/header/MetadataManager.h
        SOURCES src/cpp/MetadataManager.cpp
        SOURCES src/cpp/metadata/BaseMetadataProvider.cpp
        SOURCES src/cpp/metadata/FernsehserienProvider.h
        SOURCES
        SOURCES src/cpp/metadata/FernsehserienProvider.cpp
        QML_FILES src/qml/controls/TronEditPopup.qml
        SOURCES src/header/RipJob.h
        SOURCES src/cpp/RipJob.cpp
)

target_include_directories(appSmartripper_Neo PRIVATE
    src/header
    src/cpp
    ${DVDREAD_INCLUDE_DIRS}
)

# Übergibt den absoluten Source-Pfad an den Code, damit direkt auf den Assets gearbeitet wird
target_compile_definitions(appSmartripper_Neo PRIVATE
    SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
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
    Qt6::Quick
    Qt6::Widgets
    Qt6::Sql
    Qt6::Concurrent
    Qt6::Network
    Qt6::QuickControls2
    PkgConfig::AVFILTER
    ${DVDREAD_LIBRARIES}
)

install(TARGETS appSmartripper_Neo
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
