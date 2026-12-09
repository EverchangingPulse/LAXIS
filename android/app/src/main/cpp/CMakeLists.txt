cmake_minimum_required(VERSION 3.22)
project(lisp_studio LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(LISP_MOBILE_WINDOW ON CACHE BOOL "" FORCE)
set(LISP_ENABLE_X11 OFF CACHE BOOL "" FORCE)
set(LISP_ENABLE_PNG OFF CACHE BOOL "" FORCE)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../../../../.. ${CMAKE_CURRENT_BINARY_DIR}/core EXCLUDE_FROM_ALL)
add_library(lisp_studio SHARED bridge.cpp ide_bridge.cpp)
target_link_libraries(lisp_studio PRIVATE lisp_core)

set_target_properties(lisp PROPERTIES OUTPUT_NAME libnativelisp_cli.so POSITION_INDEPENDENT_CODE ON)
target_link_options(lisp PRIVATE -pie -Wl,-z,max-page-size=16384)

# Separate thin interpreter launcher for exported user applications.
add_library(laxis_app SHARED standalone_app_bridge.cpp)
target_link_libraries(laxis_app PRIVATE lisp_core)
target_link_options(laxis_app PRIVATE -Wl,-z,max-page-size=16384)
