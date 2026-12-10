# Linkable pieces of the replacement, not a complete Studio runtime.
set(laxis_standalone "${CMAKE_CURRENT_LIST_DIR}/../standalone-runtime")
add_library(laxis_android_loader_frames STATIC
    "${laxis_standalone}/studio-aot-envelope-generated.S"
    "${laxis_standalone}/studio-aot-byte.S"
    "${CMAKE_CURRENT_LIST_DIR}/image-span-buffer.S")
add_library(laxis_android_bundle_gate STATIC
    "${CMAKE_CURRENT_LIST_DIR}/startup-bundle-generated.S"
    "${CMAKE_CURRENT_LIST_DIR}/startup-bundle-transport.S")
target_link_libraries(laxis_android_bundle_gate PRIVATE laxis_android_loader_frames c)
set_target_properties(laxis_android_bundle_gate PROPERTIES
    LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)
set_target_properties(laxis_android_loader_frames PROPERTIES
    LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)

add_library(laxis_android_startup_plan STATIC
    "${CMAKE_CURRENT_LIST_DIR}/startup-plan-generated.S"
    "${CMAKE_CURRENT_LIST_DIR}/startup-plan-transport.c")
target_link_libraries(laxis_android_startup_plan PRIVATE laxis_android_bundle_gate)
set_target_properties(laxis_android_startup_plan PROPERTIES
    LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)

add_library(laxis_android_runtime_bindings STATIC
    "${laxis_standalone}/value-arena.S"
    "${CMAKE_CURRENT_LIST_DIR}/runtime-bindings-generated.S"
    "${CMAKE_CURRENT_LIST_DIR}/runtime-bindings-transport.c")
target_link_libraries(laxis_android_runtime_bindings PRIVATE c)
set_target_properties(laxis_android_runtime_bindings PROPERTIES
    LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)

add_library(laxis_android_linked_calls STATIC
    "${CMAKE_CURRENT_LIST_DIR}/linked-calls-generated.S"
    "${CMAKE_CURRENT_LIST_DIR}/linked-calls-transport.c"
    "${CMAKE_CURRENT_LIST_DIR}/linked-function-slots.S")
target_link_libraries(laxis_android_linked_calls PRIVATE laxis_android_runtime_bindings)
set_target_properties(laxis_android_linked_calls PROPERTIES
    LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)

add_library(laxis_android_data_activation STATIC
    "${CMAKE_CURRENT_LIST_DIR}/activation-data-generated.S"
    "${CMAKE_CURRENT_LIST_DIR}/activation-data-transport.c")
target_link_libraries(laxis_android_data_activation PRIVATE laxis_android_runtime_bindings laxis_android_linked_calls)
set_target_properties(laxis_android_data_activation PROPERTIES
    LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)

add_library(laxis_android_call_frames STATIC
    "${CMAKE_CURRENT_LIST_DIR}/call-frame-generated.S"
    "${CMAKE_CURRENT_LIST_DIR}/call-frame-transport.c"
    "${CMAKE_CURRENT_LIST_DIR}/closure-slots.S")
target_link_libraries(laxis_android_call_frames PRIVATE laxis_android_linked_calls)
set_target_properties(laxis_android_call_frames PROPERTIES
    LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)

add_library(laxis_android_defn_compiler STATIC
    "${CMAKE_CURRENT_LIST_DIR}/compile-defn-generated.S"
    "${CMAKE_CURRENT_LIST_DIR}/compile-defn-transport.c")
target_link_libraries(laxis_android_defn_compiler PRIVATE laxis_android_call_frames)
set_target_properties(laxis_android_defn_compiler PROPERTIES
    LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)
