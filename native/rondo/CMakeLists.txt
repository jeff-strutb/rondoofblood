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
# The development aids (src/**/dev_*.c: the run's log, save states, the recorded runs' test mode, the lockstep records, the
# development starts) are built only with RONDO_DEV, on by default in a Debug build. Without it their headers make every hook
# an empty inline function, and the game is plain C11 on the engine alone: no environment, no files but the engine's, no
# platform header.
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  set(RONDO_DEV_DEFAULT ON)
else()
  set(RONDO_DEV_DEFAULT OFF)
endif()
option(RONDO_DEV "build the development aids (src/**/dev_*.c)" ${RONDO_DEV_DEFAULT})
file(GLOB_RECURSE RONDO_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c)
if(NOT RONDO_DEV)
  list(FILTER RONDO_SOURCES EXCLUDE REGEX "/dev_[^/]*\\.c$")
endif()
# gen/ is written with assets/ by tools/extract_assets.py (tools/tablegen: the game's tables, from the disc) and is never committed
file(GLOB RONDO_GEN CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/gen/*.c)
list(APPEND RONDO_SOURCES ${RONDO_GEN})
# the recorded runs' input and trace formats (docs/rondo/VERIFY.md section 5), for the test mode in src/system/dev_trace.c
set(RONDO_RUNS_TRACE ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/rondo/runs/trace)
if(RONDO_DEV)
  list(APPEND RONDO_SOURCES ${RONDO_RUNS_TRACE}/rondo_trace.c)
endif()
set(RONDO_ICON "")
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/icon/icon.png)
  set(RONDO_ICON ICON icon/icon.png)
endif()
npce_game(rondo SOURCES ${RONDO_SOURCES} ASSETS assets ${RONDO_ICON} TITLE "Rondo of Blood")
target_include_directories(rondo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(RONDO_DEV)
  target_include_directories(rondo PRIVATE ${RONDO_RUNS_TRACE})
  target_compile_definitions(rondo PRIVATE RONDO_DEV)
endif()
# C11 as the standard has it; the development aids use the system's own calls (POSIX, the linker's sections), so a build with
# them takes the compiler's extensions
set_target_properties(rondo PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS ${RONDO_DEV})
# npce_songs and npce_canvas only if INVENTORY.md finds the game used the card's PSG player or drawing routines
target_link_libraries(rondo PRIVATE npce_font)
if(APPLE)
  # each link dates the .app itself, so that Finder shows when the program in it was built
  add_custom_command(TARGET rondo POST_BUILD COMMAND touch "$<TARGET_BUNDLE_DIR:rondo>" VERBATIM)
endif()
if(NOT MSVC)
  target_compile_options(rondo PRIVATE -Wall -Wextra)
endif()
# a fault (src/system/fault.h, a value the game's code never makes) ends the run, naming it, in a development build; a release
# build logs it once and the game goes on its defined way
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  set(RONDO_STOP_ON_FAULT_DEFAULT ON)
else()
  set(RONDO_STOP_ON_FAULT_DEFAULT OFF)
endif()
option(RONDO_STOP_ON_FAULT "stop the run at the first fault (src/system/fault.h)" ${RONDO_STOP_ON_FAULT_DEFAULT})
if(RONDO_STOP_ON_FAULT)
  target_compile_definitions(rondo PRIVATE RONDO_STOP_ON_FAULT)
endif()
