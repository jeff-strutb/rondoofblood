# Rondo of Blood on NativePCE: tools/npce-build PLATFORM native/rondo builds it (NPCE_ROOT set by the tool, or by the
# caller with -DNPCE_ROOT=path/to/nativepce). Every .c under src/ is a source, so later stages add files without
# editing this one. assets/ and gen/ are written by tools/extract_assets.py and are never committed.
cmake_minimum_required(VERSION 3.16)
if(NOT TARGET npce)
  project(rondo C)
  if(NOT NPCE_ROOT)
    message(FATAL_ERROR "rondo: give NPCE_ROOT, the nativepce checkout (tools/npce-build does)")
  endif()
  add_subdirectory(${NPCE_ROOT} npce)
endif()
include(${NPCE_ROOT}/cmake/NpceGame.cmake)
file(GLOB_RECURSE RONDO_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c)
# gen/ is written with assets/ by tools/extract_assets.py (tools/tablegen: the game's tables, from the disc) and is never committed
file(GLOB RONDO_GEN CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/gen/*.c)
list(APPEND RONDO_SOURCES ${RONDO_GEN})
set(RONDO_ICON "")
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/icon/icon.png)
  set(RONDO_ICON ICON icon/icon.png)
endif()
npce_game(rondo SOURCES ${RONDO_SOURCES} ASSETS assets ${RONDO_ICON} TITLE "Rondo of Blood")
target_include_directories(rondo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
# npce_songs and npce_canvas only if INVENTORY.md finds the game used the card's PSG player or drawing routines
target_link_libraries(rondo PRIVATE npce_font)
if(APPLE)
  # each link dates the .app itself, so that Finder shows when the program in it was built
  add_custom_command(TARGET rondo POST_BUILD COMMAND touch "$<TARGET_BUNDLE_DIR:rondo>" VERBATIM)
endif()
if(NOT MSVC)
  # -fno-strict-aliasing: a kind reads its object's own state through its typed view (object/object_own.h)
  target_compile_options(rondo PRIVATE -std=gnu11 -Wall -Wextra -fno-strict-aliasing)
endif()
