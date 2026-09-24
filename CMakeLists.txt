cmake_minimum_required(VERSION 3.16)
project(Smartripper_Neo VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2)

qt_standard_project_setup(REQUIRES 6.10)

find_package(PkgConfig REQUIRED)
pkg_check_modules(DVDREAD REQUIRED dvdread)

# C++ Quellen und Header definieren
set(SOURCES
    src/cpp/main.cpp

)

set(HEADERS

)

# Das ausführbare Hauptziel definieren
qt_add_executable(appSmartripper_Neo
    ${SOURCES}
    ${HEADERS}
)

# Qt 6 QML-Modul mit Pfaden aus dem qml-Ordner
qt_add_qml_module(appSmartripper_Neo
    URI Smartripper_Neo
    QML_FILES
        src/qml/Main.qml
        src/qml/panels/SourcePanel.qml
        src/qml/panels/ButtonbarPanel.qml

        src/qml/panels/ConsolePanel.qml
        src/qml/panels/TargetPanel.qml
        src/qml/themes/TronTheme.qml
        src/qml/panels/ProgressPanel.qml

        src/qml/dialogs/DriveSelectDialog.qml
        src/qml/dialogs/FilterChooseDialog.qml
    RESOURCES
        Projekt_Checkliste.txt

    SOURCES src/header/DvdReaderBackend.h
    SOURCES src/cpp/DriveManager.cpp
    SOURCES src/header/DriveManager.h
    SOURCES src/header/RipManager.h
    SOURCES src/cpp/RipManager.cpp
    SOURCES src/header/TitleTreeModel.h
    SOURCES src/cpp/TitleTreeModel.cpp
    SOURCES src/header/ChapterModel.h
    SOURCES src/cpp/ChapterModel.cpp
    SOURCES src/header/LanguageUtils.h
    SOURCES src/header/DvdAnalyzer.h
    SOURCES src/cpp/DvdAnalyzer.cpp
    SOURCES src/header/StreamFilterManager.h
    SOURCES src/cpp/StreamFilterManager.cpp
    SOURCES src/header/CombinedStreamModel.h
    SOURCES src/cpp/CombinedStreamModel.cpp
    SOURCES src/header/CombinedStreamItem.h
    SOURCES src/cpp/DvdReaderBackend.cpp
    QML_FILES src/qml/panels/WorkerPanel.qml
)

target_include_directories(appSmartripper_Neo PRIVATE
    src/header
    ${DVDREAD_INCLUDE_DIRS}
)

set_target_properties(appSmartripper_Neo PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appSmartripper_Neo PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    ${DVDREAD_LIBRARIES}
)

install(TARGETS appSmartripper_Neo
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)