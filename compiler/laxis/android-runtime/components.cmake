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
    "${CMAKE_CURRENT_LIST_DIR}/startup-plan-limits-generated.S"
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

# The experimental compile-defn / call-frame sources emit and dispatch
# typed records, not user-program assembly. They are intentionally not
# Android build targets. Do not link them as a native compiler fallback.

# A complete Android target may call this with verified, build-owned input.
# This function never selects assets or declares an Android runtime target.
function(laxis_add_owned_startup_catalogue generated_catalogue)
    if(NOT IS_ABSOLUTE "${generated_catalogue}")
        message(FATAL_ERROR "The generated startup catalogue requires an absolute build path")
    endif()
    add_library(laxis_android_owned_startup STATIC
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/startup-owned-catalogue.c"
        "${generated_catalogue}")
    target_link_libraries(laxis_android_owned_startup PRIVATE laxis_android_startup_plan)
    set_target_properties(laxis_android_owned_startup PROPERTIES
        LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)
endfunction()
