cmake_minimum_required(VERSION 3.10)
project(ProjetoOpenGL)

cmake_policy(SET CMP0072 NEW)
set(OpenGL_GL_PREFERENCE GLVND)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(ProjetoOpenGL main.cpp)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(GLEW REQUIRED)    # certifique-se de ter libglew-dev instalado

target_include_directories(ProjetoOpenGL PUBLIC /usr/include/glm)
target_link_libraries(ProjetoOpenGL PUBLIC OpenGL::GL glfw GLEW::GLEW)
