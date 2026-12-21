cmake_minimum_required(VERSION 3.16)
project(singular LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(NPCE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../nativepce" CACHE PATH "NativePCE checkout for source data headers")
add_library(world
    ../rondo/gen/object_tables_stage2s_data.c
    ../rondo/gen/object_tables_stage3s_data.c
    ../rondo/gen/stage2s_data.c
    ../rondo/gen/stage3s_data.c
    courtyard_data.c
    courtyard.cpp
    bridge.cpp
    reward.cpp
    shaft.cpp
    ../rondo/gen/secret_pickup_data.c
    death.cpp
    hud.cpp
    ../rondo/gen/hud_data.c
    ../rondo/gen/system_data.c
    ../rondo/gen/standins_done_data.c
    motes.cpp
    head.cpp
    chain.cpp
    raft.cpp
    big.cpp
    serpent.cpp
    ../rondo/gen/gate_data.c
    hurt.cpp
    ../rondo/gen/player_object_data.c
    climb.cpp
    footing.cpp
    pickup.cpp
    ../rondo/gen/disc_data.c
    world.cpp
    activation.cpp
    render.cpp
    play.cpp
    attacks.cpp
    projectiles.cpp
    encounters.cpp
    rules.cpp
    walker.cpp
    ../rondo/gen/object_tables_stage2_data.c
    ../rondo/gen/player_data.c
    ../rondo/gen/stage2_data.c)
target_include_directories(world PRIVATE ../rondo/src ${NPCE_ROOT}/include)
add_library(importer
    ../rondo/gen/video_data.c
    ../rondo/gen/tile_script_data.c
    import.cpp
    graphics.cpp
    ../rondo/gen/stage2_data.c
    ../rondo/gen/system_lists_data.c
    ../rondo/gen/scene_call_data.c
    ../rondo/gen/terrain_data.c
    ../rondo/gen/camera_data.c
    ../rondo/gen/object_tables_stage2_data.c)
target_include_directories(importer PRIVATE ../rondo/src ${NPCE_ROOT}/include)
target_link_libraries(importer PUBLIC world)
add_executable(mapc mapc.cpp gate.cpp)
target_link_libraries(mapc PRIVATE importer)
enable_testing()
add_executable(world_test test.cpp)
target_link_libraries(world_test PRIVATE importer)
add_test(NAME world COMMAND world_test)
add_custom_command(OUTPUT stage1-test.world
  COMMAND mapc ${CMAKE_CURRENT_SOURCE_DIR}/stage1-test.txt stage1-test.world
  DEPENDS mapc stage1-test.txt VERBATIM)
add_custom_target(stage1_fixture ALL DEPENDS stage1-test.world)
add_dependencies(world_test stage1_fixture)
add_executable(activation_test activation_test.cpp)
target_link_libraries(activation_test PRIVATE world)
add_dependencies(activation_test stage1_fixture)
add_test(NAME activation COMMAND activation_test)
add_executable(source_test source_test.cpp)
target_include_directories(source_test PRIVATE ../rondo/src ${NPCE_ROOT}/include)
target_link_libraries(source_test PRIVATE importer)
add_dependencies(source_test stage1_fixture)
add_test(NAME source_records COMMAND source_test)
add_executable(preview preview.cpp)
target_link_libraries(preview PRIVATE world)
add_executable(render_test render_test.cpp)
target_link_libraries(render_test PRIVATE world)
add_dependencies(render_test stage1_fixture)
add_test(NAME rendering COMMAND render_test)
add_custom_command(OUTPUT stage1.world
  COMMAND mapc ${CMAKE_CURRENT_SOURCE_DIR}/stage1.txt stage1.world
  DEPENDS mapc stage1.txt VERBATIM)
add_custom_target(stage1 ALL DEPENDS stage1.world)
add_dependencies(render_test stage1)
add_dependencies(source_test stage1)
add_executable(atlasc atlas.cpp ../rondo/gen/player_data.c ../rondo/gen/sprite_data.c)
target_include_directories(atlasc PRIVATE ../rondo/src ${NPCE_ROOT}/include)
target_link_libraries(atlasc PRIVATE importer)
add_custom_command(OUTPUT player.atlas COMMAND atlasc player.atlas DEPENDS atlasc VERBATIM)
add_custom_target(poses ALL DEPENDS player.atlas)
add_executable(play_test play_test.cpp)
target_link_libraries(play_test PRIVATE world)
add_dependencies(play_test stage1 poses)
add_test(NAME traversal COMMAND play_test)
find_package(SDL3 CONFIG REQUIRED)
add_executable(scorec scorec.cpp)
target_include_directories(scorec PRIVATE ../rondo/src ${NPCE_ROOT}/include)
target_link_libraries(scorec PRIVATE world)
set(cdda ${CMAKE_CURRENT_SOURCE_DIR}/../rondo/assets/cdda)
file(GLOB tracks CONFIGURE_DEPENDS "${cdda}/*.flac" "${cdda}/../adpcm/adpcm.*.adpcm")
set(score_files town.flac battle.flac town.adpcm courtyard.adpcm bridge.adpcm)
add_custom_command(OUTPUT ${score_files} COMMAND scorec "${cdda}"
    DEPENDS scorec "${cdda}/tracks.csv" ${tracks} VERBATIM)
add_custom_target(score DEPENDS ${score_files})
if(APPLE)
    set(NPCE_HOST macos CACHE STRING "NativePCE audio host")
elseif(WIN32)
    set(NPCE_HOST windows CACHE STRING "NativePCE audio host")
else()
    set(NPCE_HOST linux CACHE STRING "NativePCE audio host")
endif()
set(NPCE_RENDER none CACHE STRING "SDL handles display")
add_subdirectory(${NPCE_ROOT} npce EXCLUDE_FROM_ALL)
add_library(score_audio music.cpp music.c
    ../rondo/src/audio/driver.c ../rondo/src/audio/channel.c ../rondo/src/audio/psg.c
    ../rondo/src/audio/sequence.c ../rondo/src/audio/voice.c
    ../rondo/src/system/fault.c ../rondo/src/data/audio_tables.c ../rondo/gen/audio_data.c)
target_include_directories(score_audio PRIVATE ../rondo/src ${NPCE_ROOT}/src/engine)
target_link_libraries(score_audio PRIVATE npce world)
add_executable(singular game.cpp)
target_link_libraries(singular PRIVATE SDL3::SDL3 score_audio)
add_dependencies(singular stage1 poses score)
add_executable(music_test music_test.cpp)
target_link_libraries(music_test PRIVATE score_audio)
add_dependencies(music_test score stage1)
add_test(NAME soundtrack COMMAND music_test)
set_tests_properties(soundtrack PROPERTIES ENVIRONMENT "NPCE_DEV_SOUND_RATE=48000;NPCE_DEV_SOUND_F32=0")
add_test(NAME display COMMAND singular --smoke)
set_tests_properties(display PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_AUDIO_DRIVER=dummy;SDL_RENDER_DRIVER=software" TIMEOUT 10)
add_executable(combat_test combat_test.cpp)
target_link_libraries(combat_test PRIVATE world)
add_dependencies(combat_test stage1 poses)
add_test(NAME combat COMMAND combat_test)

# Reference routines are linked exclusively into the differential tests.
set(original ${CMAKE_CURRENT_SOURCE_DIR}/../rondo)
file(GLOB object_tables CONFIGURE_DEPENDS ${original}/gen/object_tables_stage*_data.c)
add_library(reference STATIC
    tests/reference.c
    ${original}/src/object/stage2s_boss.c
    ${original}/src/object/stage2s_kinds.c
    ${original}/src/object/stage3s_kinds.c
    ${original}/src/object/stage3s_chain.c
    ${original}/src/data/stage3s_tables.c
    ${original}/src/data/stage2s_tables.c
    ${original}/src/data/secret_pickup_tables.c
    ${original}/src/object/secret_pickup.c
    ${original}/src/object/stage2_c_head.c
    ${original}/src/object/stage2_c_chain.c
    ${original}/src/object/stage2_c_util.c
    ${original}/src/object/loop.c
    ${original}/src/object/contact.c
    ${original}/src/object/stage2_b_raft.c
    ${original}/src/object/stage2_c_pieces.c
    ${original}/src/object/debris_burst.c
    ${original}/src/object/stage2_a_big.c
    ${original}/src/object/stage2_a_things.c
    ${original}/src/object/stage1_items.c
    ${original}/src/object/stage2_tile.c
    ${original}/src/data/gate_tables.c
    ${original}/src/object/stage2_b_water.c
    ${original}/src/object/stage2_b_kinds.c
    ${original}/src/object/stage2_c_misc.c
    ${original}/src/data/stage2_b_tables.c
    ${original}/src/data/stage2_c_tables.c
    ${original}/src/object/stage1_kinds.c
    ${original}/src/object/hit.c
    ${original}/src/object/items.c
    ${original}/src/data/disc_tables.c
    ${original}/src/data/hud_tables.c
    ${original}/src/hud/number_blend.c
    ${original}/src/hud/stage_tick.c
    ${original}/src/hud/gauge.c
    ${original}/src/hud/stage_sequence.c
    ${original}/src/system/state.c
    ${original}/src/system/progress.c
    ${original}/src/data/player_camera_tables.c
    ${original}/gen/player_camera_data.c
    ${original}/src/player/maria_objects.c
    ${original}/src/player/player_objects.c
    ${original}/src/system/standins_done.c
    ${original}/src/data/standins_done_tables.c
    ${original}/src/player/player_start.c
    ${original}/src/player/player_death.c
    ${original}/src/player/player_crashes.c
    ${original}/src/player/player_items_objects.c
    ${original}/src/player/player_object_util.c
    ${original}/src/player/player_whip.c
    ${original}/src/data/player_object_tables.c
    ${original}/src/player/player_items.c
    ${original}/src/player/player_state.c
    ${original}/src/player/player_hurt.c
    ${original}/src/data/player_hurt_tables.c
    ${original}/gen/player_hurt_data.c
    ${original}/src/player/player_stand.c
    ${original}/src/player/player_climb.c
    ${original}/src/player/player_leaves.c
    ${original}/src/player/player_terrain.c
    ${original}/src/player/player_input.c
    ${original}/src/player/player_air.c
    ${original}/src/system/pad.c
    ${original}/src/player/player_camera.c
    ${original}/src/player/player_camera_move.c
    ${original}/src/player/player_moves.c
    ${original}/src/object/stage2_a.c
    ${original}/src/object/stage2_a_walker.c
    ${original}/src/object/probe.c
    ${original}/src/object/sense.c
    ${original}/gen/object_kernel_data.c
    ${original}/src/object/object.c
    ${original}/src/math/math.c
    ${original}/src/data/player_tables.c
    ${original}/src/data/object_tables.c
    ${original}/src/data/stage2_a_tables.c
    ${original}/gen/player_data.c
    ${original}/gen/stage2_data.c
    ${object_tables})
target_include_directories(reference PRIVATE . ${original}/src ${NPCE_ROOT}/include)
add_executable(compare tests/compare.cpp)
target_include_directories(compare PRIVATE . ${original}/src ${NPCE_ROOT}/include)
target_compile_options(reference PRIVATE -ffunction-sections -fdata-sections)
if(APPLE)
    target_link_options(reference INTERFACE -Wl,-dead_strip)
else()
    target_link_options(reference INTERFACE -Wl,--gc-sections)
endif()
target_link_libraries(compare PRIVATE reference importer)
add_dependencies(compare stage1 stage1_fixture poses)
add_test(NAME reference_comparison COMMAND compare)

# Run the complete original simulation in its own process. Its State and
# object tables must never be shared with the game or the comparison reader.
file(GLOB_RECURSE baseline_sources CONFIGURE_DEPENDS "${original}/src/*.c")
list(REMOVE_ITEM baseline_sources "${original}/src/system/main.c" "${original}/src/system/dev_record.c")
file(GLOB baseline_tables CONFIGURE_DEPENDS "${original}/gen/*.c")
set(run_format "${CMAKE_CURRENT_SOURCE_DIR}/../../tests/rondo/runs/trace")
add_executable(original_run tests/original_run.c ${baseline_sources} ${baseline_tables}
    ${run_format}/rondo_trace.c)
target_include_directories(original_run PRIVATE ${original}/src ${run_format})
target_compile_definitions(original_run PRIVATE RONDO_DEV RONDO_STOP_ON_FAULT)
target_link_libraries(original_run PRIVATE npce npce_font)
add_executable(run_comparison tests/run_compare.cpp)
target_link_libraries(run_comparison PRIVATE reference importer)
target_include_directories(run_comparison PRIVATE ${original}/src ${NPCE_ROOT}/include)
add_dependencies(run_comparison stage1 original_run)
function(trace_test name script seed entry)
    add_test(NAME original_${name} COMMAND original_run
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/${script}.pads" ${name}.trace)
    set_tests_properties(original_${name} PROPERTIES FIXTURES_SETUP ${name}_trace TIMEOUT 30
        ENVIRONMENT "PORT_RESDIR=${original}/assets;RONDO_START_STAGE=2;RONDO_START_SECTION=${entry};RONDO_START_ENTRY=${entry};RONDO_START_RANDOM=${seed},0")
    add_test(NAME compare_${name} COMMAND run_comparison ${name}.trace ${seed} ${entry}
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/${script}.pads" ${script})
    set_tests_properties(compare_${name} PROPERTIES FIXTURES_REQUIRED ${name}_trace)
endfunction()
trace_test(idle idle 0 0)
trace_test(wall wall 0 0)
trace_test(street street 0 0)
trace_test(street_a street 123456789 0)
trace_test(street_b street 987654321 0)
trace_test(fight fight 0 0)
trace_test(town town 0 1)
trace_test(secret secret 0 1)
trace_test(stair_turn stair_turn 0 1)
trace_test(stair_whip stair_whip 0 1)
trace_test(stair_fall stair_fall 0 1)
