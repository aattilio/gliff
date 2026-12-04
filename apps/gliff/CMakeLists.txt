find_package(Qt6 REQUIRED COMPONENTS Core Network)
find_package(PkgConfig REQUIRED)
pkg_check_modules(XKBCOMMON REQUIRED IMPORTED_TARGET xkbcommon)
pkg_check_modules(WAYLANDCLIENT REQUIRED IMPORTED_TARGET wayland-client)
set(CMAKE_AUTOMOC ON)

add_library(gliff-proto STATIC
  src/chroma.cpp
  src/chroma.h
  src/color.cpp
  src/color.h
  src/frame.cpp
  src/frame.h
  src/framedconnection.cpp
  src/framedconnection.h
  src/hypripc.cpp
  src/hypripc.h
  src/keymap.cpp
  src/keymap.h
  src/keymapwatcher.cpp
  src/keymapwatcher.h
  src/message.cpp
  src/message.h
  src/sshprocess.cpp
  src/sshprocess.h
)
target_compile_features(gliff-proto PUBLIC cxx_std_20)
target_include_directories(gliff-proto PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(gliff-proto PUBLIC Qt6::Core Qt6::Network PkgConfig::XKBCOMMON PkgConfig::WAYLANDCLIENT)
target_compile_options(gliff-proto PRIVATE -Wall -Wextra -Wpedantic -Werror)

install(TARGETS gliff-proto ARCHIVE DESTINATION lib)
install(FILES src/chroma.h src/color.h src/frame.h src/framedconnection.h src/hypripc.h src/keymap.h src/keymapwatcher.h src/message.h src/sshprocess.h DESTINATION include/gliff)
