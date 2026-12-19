cmake_minimum_required(VERSION 3.16)
project(SolarWake LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(EMSCRIPTEN)
  add_executable(SolarWake src/main.cpp)
  target_link_options(SolarWake PRIVATE
    -sUSE_GLFW=3 -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2
    -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1048576 -sENVIRONMENT=web)
  set_target_properties(SolarWake PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/site")
  configure_file(web/index.html site/index.html COPYONLY)
  return()
endif()

# ---- GLFW (window + input), built from the bundled source in ./glfw ----
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
if(UNIX AND NOT APPLE)
  # X11 only: avoids needing the Wayland development packages on Linux.
  set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_X11     ON  CACHE BOOL "" FORCE)
endif()
add_subdirectory(glfw)

# ---- GLAD (OpenGL function loader), OpenGL 3.3 compatibility profile ----
add_library(glad STATIC glad/src/glad.c)
target_include_directories(glad PUBLIC glad/include)
target_link_libraries(glad PUBLIC ${CMAKE_DL_LIBS})

# ---- System OpenGL ----
set(OpenGL_GL_PREFERENCE GLVND)
find_package(OpenGL REQUIRED)

add_executable(SolarWake src/main.cpp)
target_link_libraries(SolarWake PRIVATE glad glfw OpenGL::GL)

if(WIN32)
  target_link_libraries(SolarWake PRIVATE winmm)
endif()
if(APPLE)
  target_compile_definitions(SolarWake PRIVATE GL_SILENCE_DEPRECATION)
endif()
if(MSVC)
  target_compile_definitions(SolarWake PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# The C Local launcher looks for a single executable in the Ninja build root.
if(NOT CMAKE_GENERATOR STREQUAL "Ninja")
  set_target_properties(SolarWake PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<0:>")
endif()
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT SolarWake)

option(SOLARWAKE_TESTS "Build simulation and optional OpenGL checks" OFF)
if(SOLARWAKE_TESTS)
  enable_testing()
  add_executable(SolarWakeCheck tests/check.cpp)
  target_link_libraries(SolarWakeCheck PRIVATE glad glfw OpenGL::GL)
  if(WIN32)
    target_link_libraries(SolarWakeCheck PRIVATE winmm)
  endif()
  if(MSVC)
    target_compile_definitions(SolarWakeCheck PRIVATE _CRT_SECURE_NO_WARNINGS)
  endif()
  add_test(NAME flight COMMAND SolarWakeCheck)
endif()
