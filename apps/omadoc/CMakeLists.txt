cmake_minimum_required(VERSION 3.21)
project(omadoc LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 DBus)
find_package(PkgConfig REQUIRED)
pkg_check_modules(POPPLER REQUIRED IMPORTED_TARGET poppler-qt6)
pkg_check_modules(FONTCONFIG REQUIRED IMPORTED_TARGET fontconfig)

file(GLOB omadoc_sources CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM omadoc_sources ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)
add_library(omadoc_core STATIC ${omadoc_sources})
target_include_directories(omadoc_core PUBLIC src)
target_link_libraries(omadoc_core PUBLIC
  Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::DBus
  PkgConfig::POPPLER PkgConfig::FONTCONFIG)
target_compile_options(omadoc_core PUBLIC -Wall -Wextra)

add_executable(omadoc src/main.cpp src/resources.qrc)
target_link_libraries(omadoc PRIVATE omadoc_core)

include(GNUInstallDirs)
install(TARGETS omadoc RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES share/omadoc.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES share/omadoc.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/omadoc)
install(FILES LICENSE-MIT DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/omadoc)
