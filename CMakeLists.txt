cmake_minimum_required(VERSION 3.21)

project(qiconbrowser
    VERSION 0.1.0
    DESCRIPTION "Icon browser for Qt6/freedesktop themes"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core Gui Widgets LinguistTools Svg)
find_package(Qt6 6.5 QUIET COMPONENTS Test)
# --- libreria core (riusabile dai test) ---
add_library(qiconbrowser_core STATIC
    src/core/IconThemeIndex.cpp
    src/core/IconThemeIndex.h
    src/core/ThemeRegistry.cpp
    src/core/ThemeRegistry.h
    src/core/IconEntry.h
    src/core/IconScanner.cpp
    src/core/IconScanner.h
    src/model/IconRoles.h
    src/model/IconModel.cpp
    src/model/IconModel.h
    src/model/CategoryModel.cpp
    src/model/CategoryModel.h
    src/model/IconFilterProxy.cpp
    src/model/IconFilterProxy.h
    src/core/IconCache.cpp
    src/core/IconCache.h
    src/core/Settings.h src/core/Settings.cpp
)
target_include_directories(qiconbrowser_core PUBLIC src)
target_link_libraries(qiconbrowser_core PUBLIC Qt6::Core Qt6::Gui)

# --- eseguibile ---
add_executable(qiconbrowser
    src/main.cpp
    src/ui/MainWindow.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.ui
    src/resources/icons.qrc
    src/ui/IconDelegate.cpp src/ui/IconDelegate.h
    src/ui/SettingsDialog.h src/ui/SettingsDialog.cpp src/ui/SettingsDialog.ui
)
target_link_libraries(qiconbrowser PRIVATE
    qiconbrowser_core
    Qt6::Widgets
    Qt6::Svg
)
# --- traduzioni ---
set(TS_FILES
    i18n/qiconbrowser_it.ts
)
qt_add_translations(qiconbrowser
    TS_FILES ${TS_FILES}
    RESOURCE_PREFIX /i18n
    LUPDATE_OPTIONS -no-obsolete
)

# --- install ---
include(GNUInstallDirs)
install(TARGETS qiconbrowser RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES data/qiconbrowser.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/QIconBrowser.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES data/qiconbrowser.metainfo.xml
    DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)

# --- test ---
enable_testing()
add_executable(tst_iconthemeindex
    tests/tst_iconthemeindex.cpp
)
target_link_libraries(tst_iconthemeindex PRIVATE
    qiconbrowser_core
    Qt6::Test
)
add_test(NAME tst_iconthemeindex COMMAND tst_iconthemeindex)

# --- CPack RPM ---
set(CPACK_PACKAGE_NAME "qiconbrowser")
set(CPACK_PACKAGE_VENDOR "Andrea G.")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "qiconbrowser")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")
set(CPACK_PACKAGE_CONTACT "Andrea G. <andreagi0@yahoo.it>")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/MarioUnoDueTreQuattro/QIconBrowser")
set(CPACK_GENERATOR "RPM")
set(CPACK_RPM_PACKAGE_LICENSE "MIT")
set(CPACK_RPM_PACKAGE_GROUP "Development/Tools")
set(CPACK_RPM_PACKAGE_AUTOREQ "yes")
set(CPACK_RPM_PACKAGE_RELEASE "1.opensuse.tumbleweed")
set(CPACK_RPM_FILE_NAME "${CPACK_PACKAGE_NAME}-${CPACK_PACKAGE_VERSION}-1.opensuse.tumbleweed.${CMAKE_SYSTEM_PROCESSOR}.rpm")

set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
    "/usr/share/applications"
    "/usr/share/icons"
    "/usr/share/icons/hicolor"
    "/usr/share/icons/hicolor/scalable"
    "/usr/share/icons/hicolor/scalable/apps"
    "/usr/share/metainfo"
)

include(CPack)