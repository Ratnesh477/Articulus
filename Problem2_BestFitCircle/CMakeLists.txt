# Linux/cross-platform build for Problem 2 (+ extra-credit ellipse fit),
# using system FreeGLUT + OpenGL. See Problem1_CircleRasterization's
# CMakeLists.txt for notes; the Visual Studio solution remains the
# primary Windows build path.
cmake_minimum_required(VERSION 3.10)
project(Problem2_BestFitCircle CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

add_executable(problem2
    main.cpp
    Canvas.cpp
    MyCanvas.cpp
    CircleFitter.cpp
    ../Common/GridModel.cpp
    ../Common/CoordinateMapper.cpp
    ../Common/GeometryUtils.cpp
    ../Extra_Credit/EllipseFitter.cpp
)

target_include_directories(problem2 PRIVATE . ../Common ../Extra_Credit)
target_link_libraries(problem2 PRIVATE OpenGL::GL OpenGL::GLU GLUT::GLUT)
