cmake_minimum_required(VERSION 3.16)
project(BlackHole LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(BlackHole WIN32
  src/main.cpp
  src/window.cpp
  src/shader.cpp
  src/render.cpp
  src/camera.cpp
  src/app_state.cpp
)

if(WIN32)
  target_link_libraries(BlackHole PRIVATE opengl32 gdi32 user32)
endif()

