cmake_minimum_required(VERSION 3.16)
project(magicwatch_os C CXX)   # LVGL's build needs a C++ compiler too

set(CMAKE_C_STANDARD 11)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(LV_BUILD_CONF_PATH ${CMAKE_SOURCE_DIR}/lv_conf.h CACHE PATH "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_SDL ON CACHE BOOL "" FORCE)
set(LV_BUILD_INSTALL OFF CACHE BOOL "" FORCE)

# Checked before the LVGL download so a missing SDL2 fails in seconds.
find_package(SDL2 QUIET)
if(NOT SDL2_FOUND)
    message(FATAL_ERROR "SDL2 development files not found. Install them, then run cmake "
                        "again (see 'Try it' in README.md).")
endif()

# Use a local copy of LVGL if there is one, otherwise download it.
if(EXISTS ${CMAKE_SOURCE_DIR}/third_party/lvgl/CMakeLists.txt)
    add_subdirectory(third_party/lvgl EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    set(FETCHCONTENT_QUIET OFF)   # show download progress
    message(STATUS "Downloading LVGL 9.6.1, about 110 MB. This happens once.")
    # Pinned to the v9.6.1 release commit, so the contents cannot change.
    FetchContent_Declare(lvgl
        URL https://github.com/lvgl/lvgl/archive/a57f5f6880774798fed780267f0c7f7ed28e4973.tar.gz)
    FetchContent_MakeAvailable(lvgl)
endif()

# The OS itself. No SDL and no PC calls in here: this is what moves to a watch.
file(GLOB OS_FONTS CONFIGURE_DEPENDS src/os/fonts/*.c)
add_library(watch_os STATIC
    src/os/os.c
    src/os/theme.c
    src/os/face.c
    src/os/launcher.c
    src/os/stopwatch.c
    src/os/timer.c
    src/os/settings.c
    ${OS_FONTS})
target_include_directories(watch_os PUBLIC src/os src/platform)
target_link_libraries(watch_os PUBLIC lvgl m)

add_executable(mwos-sim
    src/sim/main.c
    src/sim/sim_platform.c
    src/sim/tour.c)
target_link_libraries(mwos-sim PRIVATE watch_os SDL2::SDL2)

target_compile_options(watch_os PRIVATE -Wall -Wextra)
target_compile_options(mwos-sim PRIVATE -Wall -Wextra)
