cmake_minimum_required(VERSION 3.16)
project(ViceProjectDoom VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Link the C runtime statically on MSVC so the .exe needs no extra DLLs.
# The policy default makes raylib (which declares an older CMake minimum) honour it too.
set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# raylib 5.5 is downloaded and built automatically.
include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(raylib)

# Gameplay simulation (no rendering dependencies) shared by the game and tests.
add_library(vice_core STATIC src/game.cpp)
target_include_directories(vice_core PUBLIC src)

add_executable(ViceProjectDoom WIN32
    src/main.cpp
    src/renderer.cpp
    src/scene.cpp
    src/audio.cpp)
if(WIN32)
    target_sources(ViceProjectDoom PRIVATE src/resource.rc)
endif()
target_link_libraries(ViceProjectDoom PRIVATE vice_core raylib)
# GLFW header (bundled with raylib) for the input tap hooks
target_include_directories(ViceProjectDoom PRIVATE ${raylib_SOURCE_DIR}/src/external/glfw/include)

if(MSVC)
    target_link_options(ViceProjectDoom PRIVATE /ENTRY:mainCRTStartup)
elseif(MINGW)
    target_link_options(ViceProjectDoom PRIVATE -static -static-libgcc -static-libstdc++)
endif()

enable_testing()
add_executable(game_tests tests/game_tests.cpp)
target_link_libraries(game_tests PRIVATE vice_core)
add_test(NAME gameplay COMMAND game_tests)
add_test(NAME smoke COMMAND ViceProjectDoom --smoke)
