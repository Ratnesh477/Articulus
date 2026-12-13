# Linux/cross-platform build for Problem 1, using system FreeGLUT + OpenGL
# instead of the Windows-only glut32.lib/.dll supplied with the original
# starter project. The Visual Studio solution in this folder remains the
# primary, officially supplied build path on Windows; this CMake file is
# provided so the project can also be built and verified on Linux/macOS.
cmake_minimum_required(VERSION 3.10)
project(Problem1_CircleRasterization CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

add_executable(problem1
    main.cpp
    Canvas.cpp
    MyCanvas.cpp
    CircleRasterizer.cpp
    ../Common/GridModel.cpp
    ../Common/CoordinateMapper.cpp
    ../Common/GeometryUtils.cpp
)

target_include_directories(problem1 PRIVATE . ../Common)
target_link_libraries(problem1 PRIVATE OpenGL::GL OpenGL::GLU GLUT::GLUT)
