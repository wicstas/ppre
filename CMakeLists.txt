cmake_minimum_required(VERSION 3.17)

project(ppre)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS 1)

add_library(psl
src/psl/iostream.cpp
src/psl/fstream.cpp
src/psl/string.cpp
src/psl/chrono.cpp
src/psl/memory.cpp
src/psl/system.cpp
src/psl/check.cpp
)
target_include_directories(psl PUBLIC src/)
target_compile_options(psl PRIVATE -Wall -Wextra -pedantic)
set_target_properties(psl PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_executable(ppre src/main.cpp
src/core/vecmath.cpp
src/core/opengl.cpp
src/core/fileio.cpp
src/core/scene.cpp
src/core/log.cpp

src/ext/tiny_gltf/tiny_gltf.cpp
src/ext/stb_image_write.cpp
src/ext/stb_image.cpp
src/ext/glad/glad.c
)
target_include_directories(ppre PUBLIC src src/ext)

find_package(glfw3 REQUIRED)
target_link_libraries(ppre PUBLIC psl glfw)