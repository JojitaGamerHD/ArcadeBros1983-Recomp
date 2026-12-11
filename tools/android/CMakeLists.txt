cmake_minimum_required(VERSION 3.22)
project(ArcadeBrosAndroid VERSION 1.0.10 LANGUAGES C CXX)

if(NOT ANDROID)
    message(FATAL_ERROR "Use the Android NDK toolchain.")
endif()
get_filename_component(ARCADE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(ENGINE "${ARCADE_ROOT}/deps/nesrecomp-arcade")
set(CYC "${ENGINE}/runner/cyc")
set(SDL_SOURCE "" CACHE PATH "SDL2 source checkout including android-project")
set(ARCADE_ROM "" CACHE FILEPATH "Private supported ROM used to generate the native module")
set(ARCADE_RECOMPILER "" CACHE FILEPATH "NESRecomp executable for the build computer")
if(NOT EXISTS "${SDL_SOURCE}/CMakeLists.txt")
    message(FATAL_ERROR "Set SDL_SOURCE to the SDL2 source directory.")
endif()
if(ARCADE_ROM OR ARCADE_RECOMPILER)
    foreach(path IN ITEMS "${ARCADE_ROM}" "${ARCADE_RECOMPILER}")
        if(NOT EXISTS "${path}")
            message(FATAL_ERROR "Required Android build input does not exist: ${path}")
        endif()
    endforeach()
    file(SHA256 "${ARCADE_ROM}" ROM_SHA256)
    if(NOT ROM_SHA256 STREQUAL "a2a0aa437a735cd36ed29a8e7c5b3dfa10590c6203e893f1668c7995bad2b309")
        message(FATAL_ERROR "The private ROM is not the supported revision.")
    endif()

    find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)
    set(GENERATED "${CMAKE_CURRENT_BINARY_DIR}/private-module")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${ENGINE}/tools/cyc/prepare_project.py"
        --rom "${ARCADE_ROM}" --recompiler "${ARCADE_RECOMPILER}"
        --out "${GENERATED}" --game "${ARCADE_ROOT}/game.toml"
        RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "Android module generation failed:${output}\n${error}")
    endif()
    include("${GENERATED}/sources.cmake")
else()
    # Portable APK: the user selects the cartridge on the device.
    set(CYC_PROJECT_SOURCES "${CYC}/cyc_native_none.c")
endif()

set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("${SDL_SOURCE}" SDL EXCLUDE_FROM_ALL)
set(RECOMP_UI_ROOT "${ARCADE_ROOT}/recomp-ui" CACHE PATH "" FORCE)
set(RECOMP_UI_LANGUAGE "es" CACHE STRING "" FORCE)
set(RECOMP_UI_SDL3 OFF CACHE BOOL "" FORCE)
include("${RECOMP_UI_ROOT}/recomp_ui.cmake")
if(ANDROID_ABI STREQUAL "arm64-v8a")
    set(NESRECOMP_PPU_IMPL "HLE" CACHE STRING "Cycle PPU implementation (LLE or HLE)")
endif()
include("${CYC}/cyc.cmake")

set_source_files_properties("${CYC}/cyc_host.c" PROPERTIES
    COMPILE_DEFINITIONS "main=arcade_host_main")
add_library(arcade SHARED ${NESRECOMP_CYC_SOURCES} ${CYC_PROJECT_SOURCES}
    arcade_android.c frame_performance.c music_android.cpp
    "${ARCADE_ROOT}/tools/native_module/native_mode.c"
    "${ARCADE_ROOT}/tools/native_module/native_title_audio.c"
    "${ARCADE_ROOT}/src/records.c"
    "${ARCADE_ROOT}/src/player_colors.c"
    "${ARCADE_ROOT}/src/smooth_host.c"
    "${ARCADE_ROOT}/src/smooth_video.cpp")
target_include_directories(arcade PRIVATE ${NESRECOMP_CYC_INCLUDE_DIRS}
    "${ARCADE_ROOT}/src" "${ARCADE_ROOT}/tools/native_module" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(arcade PRIVATE c_std_11 cxx_std_17)
# SDL resolves SDL_main by name. Calls between the engine and game code stay private.
set_target_properties(arcade PROPERTIES C_VISIBILITY_PRESET hidden
    CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN YES)
# The cycle scheduler and hardware services call across C files on every NES
# cycle. Android's Clang can optimize those calls across the library boundary.
include(CheckIPOSupported)
check_ipo_supported(RESULT arcade_ipo)
if(arcade_ipo)
    set_property(TARGET arcade PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
endif()
target_compile_definitions(arcade PRIVATE
    ARCADE_NATIVE_MENU ARCADE_STAGE_EFFECTS CYC_GAME_PLAYERS=2 NESRECOMP_GAME_PLAYERS=2 CYC_GAME_REGION=0
    "CYC_BUILD_VERSION=\"${PROJECT_VERSION}-android\"")
target_link_libraries(arcade PRIVATE ${NESRECOMP_CYC_LIBRARIES} SDL2::SDL2 ${CMAKE_DL_LIBS})
set_property(TARGET arcade PROPERTY NESRECOMP_CYCLE_BACKEND TRUE)
set_property(TARGET arcade PROPERTY NESRECOMP_CYC_HOST_EXTRAS TRUE)
nesrecomp_cyc_enable_sdl(arcade NO_DEV_UI)
nesrecomp_cyc_enable_recomp_ui(arcade
    ROM_SHA256 "0cc334007d3eae698cdcd034d12ec9bab2b5266e85bc703cf24ccb4e2d63b654")
