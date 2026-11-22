cmake_minimum_required(VERSION 3.20)
project(nbody LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenMP REQUIRED)

include(FetchContent)
FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW TRUE
)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(raylib)

add_executable(nbody
        src/main.cpp
        src/main.cpp
        include/render/render.hpp
        include/sim/particle_system.hpp
        include/sim/integrator.hpp
        include/sim/octree.hpp
        src/render/render.cpp
        src/sim/integrator.cpp
        src/sim/octree.cpp
        src/sim/particle_system.cpp
        #src/sim/particle_system.cpp
        #src/sim/octree.cpp
        #src/sim/integrator.cpp
        #src/render/renderer.cpp
        #src/main.cpp
        #src/main.cpp
)

target_include_directories(nbody PRIVATE include)
target_link_libraries(nbody PRIVATE raylib OpenMP::OpenMP_CXX)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(nbody PRIVATE
            -Wall -Wextra
            $<$<CONFIG:Release>:-O3 -march=native>
    )
endif()