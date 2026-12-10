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

# Editor scanner is compiled LAXIS. Only the small AAPCS/JNI adapters are
# handwritten. Checking in deterministic assembly keeps builds bootstrappable
# without running an offline compiler on a phone.
enable_language(C ASM)
set(laxis_editor_sources ${CMAKE_CURRENT_LIST_DIR}/../../../../../compiler/laxis/standalone-runtime)
add_library(laxis_editor SHARED
    ${laxis_editor_sources}/editor-delimiter-generated.S
    ${laxis_editor_sources}/editor-inline-generated.S
    ${laxis_editor_sources}/editor-inline-request.S
    ${laxis_editor_sources}/editor-inline-events.S
    ${laxis_editor_sources}/editor-inline-nodes.S
    ${laxis_editor_sources}/value-arena.S
    ${laxis_editor_sources}/layout-lexeme.S
    ${laxis_editor_sources}/editor-buffers.S
    ${laxis_editor_sources}/editor-jni.S
    ${laxis_editor_sources}/studio-wire-buffer.S)
set_target_properties(laxis_editor PROPERTIES LINKER_LANGUAGE C)
target_link_options(laxis_editor PRIVATE -nostdlib -Wl,--as-needed,--no-undefined,-z,max-page-size=16384)
target_link_libraries(laxis_editor PRIVATE c)
