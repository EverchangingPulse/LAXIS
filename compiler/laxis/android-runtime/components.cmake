# Linkable pieces of the replacement, not a complete Studio runtime.
set(laxis_standalone "${CMAKE_CURRENT_LIST_DIR}/../standalone-runtime")
add_library(laxis_android_loader_frames STATIC
    "${laxis_standalone}/studio-aot-envelope-generated.S"
    "${laxis_standalone}/studio-aot-byte.S"
    "${CMAKE_CURRENT_LIST_DIR}/image-span-buffer.S")
set_target_properties(laxis_android_loader_frames PROPERTIES
    LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)
