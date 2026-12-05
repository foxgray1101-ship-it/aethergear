cmake_minimum_required(VERSION 3.16)
project(aethergear LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SDL2 REQUIRED)

add_executable(aethergear
  src/main.cpp
  src/gfx.cpp
  src/audio.cpp
  src/content.cpp
  src/world.cpp
  src/world_draw.cpp
  src/hud.cpp
  src/journal.cpp
  src/cinema.cpp
  src/battle.cpp
  src/trials.cpp
  src/trial_a.cpp
  src/trial_b.cpp
  src/trial_c.cpp
)

target_link_libraries(aethergear PRIVATE SDL2::SDL2)
if (WIN32 AND TARGET SDL2::SDL2main)
  target_link_libraries(aethergear PRIVATE SDL2::SDL2main)
endif()
target_compile_options(aethergear PRIVATE -Wall -Wextra)
