cmake_minimum_required(VERSION 3.16)
project(native_lisp LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
find_package(Threads REQUIRED)
find_path(BOOST_INCLUDE_DIR boost/multiprecision/cpp_int.hpp REQUIRED)
option(LISP_MOBILE_WINDOW "Build embedded mobile window backend" OFF)
option(LISP_ENABLE_X11 "Build the X11 graphical backend" ON)
option(LISP_ENABLE_PNG "Build PNG image support" ON)
set(LISP_STDLIB_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/lib/collections.lxs")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${LISP_STDLIB_SOURCE}")
file(READ "${LISP_STDLIB_SOURCE}" LISP_STDLIB_BOOTSTRAP)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/lib/sequence.lxs" LISP_SEQUENCE_BOOTSTRAP)
configure_file(src/stdlib_bootstrap.hpp.in "${CMAKE_CURRENT_BINARY_DIR}/generated/stdlib_bootstrap.hpp" @ONLY)
foreach(WIKI_INPUT IN ITEMS wiki.lxs wiki-entries.lxd wiki-terms.lxd)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/lib/${WIKI_INPUT}")
endforeach()
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/lib/wiki.lxs" LISP_WIKI_SOURCE)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/lib/wiki-entries.lxd" LISP_WIKI_ENTRIES)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/lib/wiki-terms.lxd" LISP_WIKI_TERMS)
configure_file(src/wiki_bootstrap.hpp.in "${CMAKE_CURRENT_BINARY_DIR}/generated/wiki_bootstrap.hpp" @ONLY)
set(STUDIO_ALIEN_SCOPED_INPUT "${CMAKE_CURRENT_SOURCE_DIR}/ide/alien-git-scoped-merge.lxs")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${STUDIO_ALIEN_SCOPED_INPUT}")
file(READ "${STUDIO_ALIEN_SCOPED_INPUT}" STUDIO_ALIEN_SCOPED_SOURCE)
configure_file(src/studio_alien_scoped.hpp.in "${CMAKE_CURRENT_BINARY_DIR}/generated/studio_alien_scoped.hpp" @ONLY)
set(LAXIS_PORT_SOURCE_DIR "" CACHE PATH "Source root of the independent LAXIS compiler")
set(LAXIS_ACTIVATION_SOURCES src/native-activation.cpp)
if(LAXIS_PORT_SOURCE_DIR)
    set(port_host "${LAXIS_PORT_SOURCE_DIR}/aot-host")
    set(LAXIS_ACTIVATION_SOURCES "${port_host}/module-set.cpp" "${port_host}/port-files.cpp")
    set(LAXIS_PORT_BOOTSTRAP_HEADER "" CACHE FILEPATH
        "Bootstrap header produced by the preserved LAXIS compiler")
    set(bootstrap_header "${CMAKE_CURRENT_BINARY_DIR}/generated/laxis-port-compiler.hpp")
    if(LAXIS_PORT_BOOTSTRAP_HEADER)
        if(NOT EXISTS "${LAXIS_PORT_BOOTSTRAP_HEADER}")
            message(FATAL_ERROR "Missing native LAXIS bootstrap bundle")
        endif()
        configure_file("${LAXIS_PORT_BOOTSTRAP_HEADER}" "${bootstrap_header}" COPYONLY)
    else()
        message(STATUS "Native compiler bootstrap absent; independent compile-file will report a blocker")
        configure_file("${port_host}/laxis-port-compiler.hpp.in" "${bootstrap_header}" COPYONLY)
    endif()
endif()
add_library(lisp_core src/conditions.cpp src/lisp.cpp src/metaprogramming.cpp src/arm64.cpp src/managed-frame.cpp ${LAXIS_ACTIVATION_SOURCES} src/heap.cpp src/parallel.cpp src/bytecode_vm.cpp src/symbol.cpp src/bigint.cpp src/collections.cpp src/advanced_collections.cpp src/objects.cpp src/timers.cpp src/ide_host.cpp src/network.cpp src/graphics.cpp)
if(LAXIS_PORT_SOURCE_DIR)
    target_include_directories(lisp_core PUBLIC "${port_host}")
    target_compile_definitions(lisp_core PUBLIC LAXIS_PORT_AOT)
endif()
# Android reconciles overrides using compiled LAXIS and rooted system I/O.
if(ANDROID AND ANDROID_ABI STREQUAL "arm64-v8a" AND LAXIS_PORT_SOURCE_DIR)
    enable_language(ASM)
    set(boot_runtime "${CMAKE_CURRENT_SOURCE_DIR}/compiler/laxis/standalone-runtime")
    target_sources(lisp_core PRIVATE "${boot_runtime}/studio-boot-generated.S"
                                     "${boot_runtime}/studio-boot-io.S"
                                     "${boot_runtime}/studio-json-stream-generated.S"
                                     "${boot_runtime}/studio-layout-lex-generated.S"
                                     "${boot_runtime}/studio-layout-data-generated.S"
                                     "${boot_runtime}/studio-aot-envelope-generated.S"
                                     "${boot_runtime}/studio-aot-byte.S"
                                     "${boot_runtime}/device-dispatch-generated.S"
                                     "${boot_runtime}/collection-policy-generated.S"
                                     "${boot_runtime}/layout-lex-driver.S"
                                     "${boot_runtime}/layout-token-buffer.S"
                                     "${boot_runtime}/layout-token-cursor.S"
                                     "${boot_runtime}/layout-lexeme.S"
                                     "${boot_runtime}/value-arena.S"
                                     "${boot_runtime}/studio-wire-buffer.S"
                                     "${boot_runtime}/workspace-read.S")
    target_compile_definitions(lisp_core PRIVATE LAXIS_COMPILED_BOOT_OVERRIDE)
    set_source_files_properties("${port_host}/port-files.cpp" PROPERTIES COMPILE_DEFINITIONS LAXIS_COMPILED_AOT_ENVELOPE)
    set_source_files_properties("${port_host}/module-set.cpp" PROPERTIES COMPILE_DEFINITIONS LAXIS_COMPILED_AOT_ENVELOPE)
    set_source_files_properties(src/lisp.cpp PROPERTIES COMPILE_DEFINITIONS LAXIS_COMPILED_DEVICE)
    set_source_files_properties(src/collections.cpp PROPERTIES COMPILE_DEFINITIONS LAXIS_COMPILED_COLLECTION_POLICY)
    set_source_files_properties(src/ide_host.cpp PROPERTIES COMPILE_DEFINITIONS "LAXIS_COMPILED_JSON_STREAM;LAXIS_COMPILED_LAYOUT_READER")
else()
    target_sources(lisp_core PRIVATE src/device.cpp src/library_image.cpp src/bounded_queue.cpp src/graph_collections.cpp src/trie.cpp)
endif()
if(ANDROID AND ANDROID_ABI STREQUAL "arm64-v8a" AND LAXIS_PORT_SOURCE_DIR AND NOT LISP_ENABLE_PNG)
    target_sources(lisp_core PRIVATE "${boot_runtime}/ppm-codec-generated.S")
    set_property(SOURCE src/graphics.cpp APPEND PROPERTY COMPILE_DEFINITIONS LAXIS_COMPILED_PPM)
else()
    target_sources(lisp_core PRIVATE src/image.cpp)
endif()
if(LISP_MOBILE_WINDOW)
    if(ANDROID AND ANDROID_ABI STREQUAL "arm64-v8a" AND LAXIS_PORT_SOURCE_DIR)
        target_sources(lisp_core PRIVATE "${boot_runtime}/mobile-window-dispatch-generated.S")
        set_property(SOURCE src/graphics.cpp APPEND PROPERTY COMPILE_DEFINITIONS LAXIS_COMPILED_MOBILE_WINDOW)
    else()
        target_sources(lisp_core PRIVATE src/mobile_window.cpp)
    endif()
    target_compile_definitions(lisp_core PUBLIC LISP_MOBILE_WINDOW)
else()
    target_sources(lisp_core PRIVATE src/window.cpp)
endif()
set_target_properties(lisp_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(lisp_core PUBLIC Threads::Threads)
target_include_directories(lisp_core PUBLIC src PRIVATE ${BOOST_INCLUDE_DIR} "${CMAKE_CURRENT_BINARY_DIR}/generated")
if(LISP_ENABLE_X11 AND NOT LISP_MOBILE_WINDOW)
    find_package(X11 QUIET)
    if(X11_FOUND)
        target_link_libraries(lisp_core PUBLIC X11::X11)
        target_compile_definitions(lisp_core PUBLIC LISP_X11)
        message(STATUS "Lisp graphics: X11 windows enabled")
    else()
        message(STATUS "Lisp graphics: headless canvas only (X11 not found)")
    endif()
endif()
if(LISP_ENABLE_PNG)
    find_package(PNG QUIET)
    if(PNG_FOUND)
        target_link_libraries(lisp_core PUBLIC PNG::PNG)
        target_compile_definitions(lisp_core PUBLIC LISP_PNG)
        message(STATUS "Lisp graphics: PNG enabled")
    endif()
endif()
target_compile_options(lisp_core PRIVATE -Wall -Wextra -Wpedantic)
add_executable(lisp src/main.cpp)
target_link_libraries(lisp PRIVATE lisp_core)
if(ANDROID AND ANDROID_ABI STREQUAL "arm64-v8a" AND LAXIS_PORT_SOURCE_DIR)
    target_compile_definitions(lisp PRIVATE LAXIS_NATIVE_LIBRARY_CLI)
endif()
# Desktop/Termux analyzer subprocess for the external stdio language server.
# Do not link this into Android Studio or add it to the APK build.
if(NOT ANDROID)
    add_executable(laxis-lsp-analysis src/laxis_lsp_analysis.cpp)
    target_link_libraries(laxis-lsp-analysis PRIVATE lisp_core)
endif()
if(LAXIS_PORT_SOURCE_DIR)
    add_executable(lisp_native_android_bundle_tests EXCLUDE_FROM_ALL
        "${LAXIS_PORT_SOURCE_DIR}/tests-native-android-bundle.cpp")
    target_link_libraries(lisp_native_android_bundle_tests PRIVATE lisp_core)
    add_executable(lisp_native_lexical_unwind_tests EXCLUDE_FROM_ALL
        "${LAXIS_PORT_SOURCE_DIR}/tests-native-lexical-unwind.cpp")
    target_include_directories(lisp_native_lexical_unwind_tests PRIVATE
        "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_link_libraries(lisp_native_lexical_unwind_tests PRIVATE lisp_core)
    add_executable(lisp_native_build_cache_tests EXCLUDE_FROM_ALL
        "${LAXIS_PORT_SOURCE_DIR}/tests-native-build-cache.cpp")
    target_link_libraries(lisp_native_build_cache_tests PRIVATE lisp_core)
    add_executable(lisp_native_build_kit_tests EXCLUDE_FROM_ALL
        "${LAXIS_PORT_SOURCE_DIR}/tests-native-build-kit-apk.cpp")
    target_link_libraries(lisp_native_build_kit_tests PRIVATE lisp_core)
endif()
enable_testing()
if(TARGET laxis-lsp-analysis)
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(NAME laxis_lsp_protocol COMMAND "${CMAKE_COMMAND}" -E env
            "LAXIS_LSP_ANALYSIS_BINARY=$<TARGET_FILE:laxis-lsp-analysis>" "PYTHONDONTWRITEBYTECODE=1"
            "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_laxis_lsp.py")
    endif()
endif()
add_executable(lisp_tests tests/tests.cpp)
target_link_libraries(lisp_tests PRIVATE lisp_core)
target_compile_definitions(lisp_tests PRIVATE LISP_EXAMPLE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/examples")
add_test(NAME core COMMAND lisp_tests)
add_executable(lisp_benchmarks tests/benchmarks.cpp)
target_link_libraries(lisp_benchmarks PRIVATE lisp_core)
target_compile_definitions(lisp_benchmarks PRIVATE LISP_EXAMPLE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/examples" LISP_LIBRARY_DIR="${CMAKE_CURRENT_SOURCE_DIR}/lib")

if(LISP_MOBILE_WINDOW)
    add_executable(lisp_mobile_tests tests/mobile_tests.cpp)
    target_link_libraries(lisp_mobile_tests PRIVATE lisp_core)
    add_test(NAME mobile COMMAND lisp_mobile_tests)
endif()
add_executable(lisp_n07_console_tests tests/n07_console.cpp)
target_link_libraries(lisp_n07_console_tests PRIVATE lisp_core)
add_test(NAME n07_console COMMAND lisp_n07_console_tests ${CMAKE_CURRENT_SOURCE_DIR}/lib ${CMAKE_CURRENT_BINARY_DIR})
add_executable(lisp_wiki_studio_tests tests/wiki_studio.cpp)
target_link_libraries(lisp_wiki_studio_tests PRIVATE lisp_core)
add_test(NAME wiki_studio COMMAND lisp_wiki_studio_tests ${CMAKE_CURRENT_SOURCE_DIR}/android/app/src/main/assets/studio.lxs ${CMAKE_CURRENT_BINARY_DIR})
add_test(NAME wiki_ui COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/sequence.lxs ${CMAKE_CURRENT_SOURCE_DIR}/lib/ui.lxs ${CMAKE_CURRENT_SOURCE_DIR}/ide/wiki-ui.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/wiki_ui.lxs)
add_executable(lisp_ide_recovery_tests tests/ide_recovery_tests.cpp)
target_link_libraries(lisp_ide_recovery_tests PRIVATE lisp_core)
add_test(NAME ide_recovery COMMAND lisp_ide_recovery_tests ${CMAKE_CURRENT_SOURCE_DIR}/android/app/src/main/assets/studio.lxs)
add_executable(lisp_ide_tests tests/ide_tests.cpp)
target_link_libraries(lisp_ide_tests PRIVATE lisp_core)
add_test(NAME ide COMMAND lisp_ide_tests ${CMAKE_CURRENT_SOURCE_DIR}/android/app/src/main/assets/studio.lxs)
if(UNIX)
    add_executable(lisp_git_panel_tests tests/git_panel_tests.cpp)
    target_link_libraries(lisp_git_panel_tests PRIVATE lisp_core)
    add_test(NAME git_panel COMMAND lisp_git_panel_tests ${CMAKE_CURRENT_SOURCE_DIR}/android/app/src/main/assets/studio.lxs)
endif()

add_test(NAME graph_collections COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/tests/graph.lxs)
add_test(NAME http_validation COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/http.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/http_validation.lxs)
add_test(NAME trie_collections COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/tests/trie.lxs)
add_test(NAME promise_values COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/tests/promise.lxs)
add_test(NAME delay_values COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/lazy.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/delay.lxs)
add_test(NAME force_with_budget_values COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/lazy.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/force_with_budget.lxs)
add_test(NAME force_with_budget_binding COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/tests/force_with_budget_binding.lxs)
add_test(NAME delay_force_values COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/lazy.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/delay_force.lxs)
add_test(NAME lazy_object_slots COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/lazy.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/lazy_object_slots.lxs)
add_test(NAME lazy_list_values COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/sequence.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/lazy_list.lxs)
add_test(NAME wiki_values COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/wiki.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/wiki.lxs)
set_tests_properties(wiki_values PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
add_test(NAME wiki_beginner_examples COMMAND lisp run
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/sequence.lxs
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/lazy.lxs
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/wiki_beginner_examples.lxs)
add_executable(lisp_editor_delimiter_tests tests/editor_delimiters.cpp)
target_link_libraries(lisp_editor_delimiter_tests PRIVATE lisp_core)
add_test(NAME editor_delimiter_lexical_context COMMAND lisp_editor_delimiter_tests)
add_test(NAME editor_delimiter_reference COMMAND lisp run
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/editor_delimiter_reference.lxs
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/editor_delimiters.lxs)
add_test(NAME editor_delimiter_policy COMMAND lisp run
    ${CMAKE_CURRENT_SOURCE_DIR}/android/app/src/main/assets/docs/editor-delimiters.lxs
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/editor_delimiter_policy.lxs)
add_executable(lisp_editor_refactor_syntax_tests tests/editor_refactor_syntax.cpp)
target_link_libraries(lisp_editor_refactor_syntax_tests PRIVATE lisp_core)
add_test(NAME editor_refactor_syntax COMMAND lisp_editor_refactor_syntax_tests)
foreach(route IN ITEMS binding_index change_signature inline macro_preview
                       safe_delete inspections call_hierarchy structural_search implementations
                       structural_edit test_explorer inline_completion live_diagnostics debugger build_declarations)
    add_executable(lisp_editor_${route}_tests tests/editor_${route}.cpp)
    target_link_libraries(lisp_editor_${route}_tests PRIVATE lisp_core)
    add_test(NAME editor_${route} COMMAND lisp_editor_${route}_tests)
endforeach()
add_executable(lisp_standalone_app_tests tests/standalone_app.cpp)
target_link_libraries(lisp_standalone_app_tests PRIVATE lisp_core)
add_test(NAME standalone_app COMMAND lisp_standalone_app_tests ${CMAKE_CURRENT_SOURCE_DIR}/examples/standalone-counter)
add_test(NAME standalone_app_plan COMMAND lisp run
    ${CMAKE_CURRENT_SOURCE_DIR}/android/app/src/main/assets/docs/standalone-app-plan.lxs
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/standalone_app_plan.lxs)
add_executable(lisp_editor_voice_code_tests tests/editor_voice_code.cpp)
target_link_libraries(lisp_editor_voice_code_tests PRIVATE lisp_core)
add_test(NAME editor_voice_code COMMAND lisp_editor_voice_code_tests
    ${CMAKE_CURRENT_SOURCE_DIR}/android/app/src/main/assets/docs/editor-voice-code-native.lxs)
add_test(NAME editor_extract_function_reference COMMAND lisp run
    ${CMAKE_CURRENT_SOURCE_DIR}/ide/editor-refactor.lxs
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/editor_refactor.lxs)
foreach(route IN ITEMS method class move)
    add_test(NAME editor_refactor_${route}_reference COMMAND lisp run
        ${CMAKE_CURRENT_SOURCE_DIR}/ide/editor-refactor.lxs
        ${CMAKE_CURRENT_SOURCE_DIR}/ide/editor-refactor-${route}.lxs
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/editor_refactor_${route}.lxs)
endforeach()
add_test(NAME lazy_array_values COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/lazy.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/lazy_array.lxs)
add_test(NAME lazy_vector_values COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/lazy.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/lazy_vector.lxs)
add_test(NAME lazy_tuple_values COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/lazy.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/lazy_tuple.lxs)
add_test(NAME random_values COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/tests/random.lxs)
add_test(NAME shared_lazy_values COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/tests/shared_lazy.lxs)
add_executable(lisp_shared_lazy_slot_tests tests/shared_lazy_slot_tests.cpp)
target_link_libraries(lisp_shared_lazy_slot_tests PRIVATE lisp_core)
add_test(NAME shared_lazy_slots COMMAND lisp_shared_lazy_slot_tests)
set_tests_properties(shared_lazy_slots PROPERTIES TIMEOUT 10)
add_test(NAME lazy_builder_values COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/lazy.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/lazy_builder.lxs)
add_test(NAME bounded_queue COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/tests/bounded_queue.lxs)

add_test(NAME stdlib COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/math.lxs ${CMAKE_CURRENT_SOURCE_DIR}/lib/sequence.lxs ${CMAKE_CURRENT_SOURCE_DIR}/lib/linalg.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.lxs)
add_test(NAME lazy_matrix_values COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/sequence.lxs ${CMAKE_CURRENT_SOURCE_DIR}/lib/linalg.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/lazy_matrix.lxs)
add_test(NAME conditional COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/tests/conditional.lxs)
add_executable(lisp_g05_vm_debug_tests tests/g05_vm_debug.cpp)
target_link_libraries(lisp_g05_vm_debug_tests PRIVATE lisp_core)
add_test(NAME g05_vm_debug COMMAND lisp_g05_vm_debug_tests ${CMAKE_CURRENT_SOURCE_DIR}/lib)
add_executable(lisp_compact_vm_tests tests/compact_vm_runner.cpp)
target_link_libraries(lisp_compact_vm_tests PRIVATE lisp_core)
add_test(NAME bytecode COMMAND lisp_compact_vm_tests ${CMAKE_CURRENT_SOURCE_DIR}/lib/sequence.lxs ${CMAKE_CURRENT_SOURCE_DIR}/lib/bytecode.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/bytecode.lxs)
add_test(NAME conditions COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/sequence.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/conditions.lxs)

add_test(NAME assistant COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/assistant.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/assistant.lxs)

add_test(NAME assistant_budgeted COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/assistant.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/assistant-budgeted.lxs)
add_test(NAME assistant_efficiency COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/assistant.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/assistant-efficiency.lxs)

add_executable(lisp_library_image_tests tests/library_image_tests.cpp)
target_link_libraries(lisp_library_image_tests PRIVATE lisp_core)
add_test(NAME library_image COMMAND lisp_library_image_tests)

add_test(NAME meta COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/sequence.lxs ${CMAKE_CURRENT_SOURCE_DIR}/lib/bytecode.lxs ${CMAKE_CURRENT_SOURCE_DIR}/lib/meta.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/meta.lxs)

add_test(NAME meta_extended COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/sequence.lxs ${CMAKE_CURRENT_SOURCE_DIR}/lib/bytecode.lxs ${CMAKE_CURRENT_SOURCE_DIR}/lib/meta.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/meta_extended.lxs)
add_test(NAME meta_advanced COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/sequence.lxs ${CMAKE_CURRENT_SOURCE_DIR}/lib/meta.lxs ${CMAKE_CURRENT_SOURCE_DIR}/lib/control.lxs ${CMAKE_CURRENT_SOURCE_DIR}/lib/optimizer.lxs ${CMAKE_CURRENT_SOURCE_DIR}/lib/ui.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/meta_advanced.lxs)

add_test(NAME indexed_data COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/scripts/test-indexed-data.sh $<TARGET_FILE:lisp>)

add_test(NAME advanced_collections COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/scripts/test-collections.sh $<TARGET_FILE:lisp>)

add_test(NAME macro_isolation COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/scripts/test-macro-isolation.sh $<TARGET_FILE:lisp>)

add_executable(lisp_ide_reload_tests tests/ide_reload_tests.cpp)
target_link_libraries(lisp_ide_reload_tests PRIVATE lisp_core)
add_test(NAME ide_reload COMMAND lisp_ide_reload_tests ${CMAKE_CURRENT_SOURCE_DIR}/android/app/src/main/assets/studio.lxs)

add_test(NAME unicode COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/tests/unicode.lxs)

add_test(NAME agent_team COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/assistant.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/agent-team.lxs)

add_executable(lisp_device_tests tests/device_tests.cpp)
target_link_libraries(lisp_device_tests PRIVATE lisp_core)
add_test(NAME device COMMAND lisp_device_tests)

add_test(NAME laxis_project COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/scripts/test-laxis-project.sh $<TARGET_FILE:lisp>)

add_test(NAME github_json COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/sequence.lxs ${CMAKE_CURRENT_SOURCE_DIR}/ide/github.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/github-json.lxs)

add_test(NAME alien_git COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/alien-git.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/alien-git.lxs)

add_test(NAME project_source_discovery COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/sequence.lxs ${CMAKE_CURRENT_SOURCE_DIR}/ide/project-system.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/project-source-discovery.lxs)
add_test(NAME project_manifest_w10 COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/sequence.lxs ${CMAKE_CURRENT_SOURCE_DIR}/ide/project-system.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/project_manifest_w10.lxs)
add_test(NAME project_snapshot COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/sequence.lxs ${CMAKE_CURRENT_SOURCE_DIR}/ide/project-system.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/project-snapshot.lxs)
add_test(NAME project_search_read COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/tests/project_search_read.lxs)
set_tests_properties(project_search_read PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests)
add_test(NAME editor_symbol_file_match COMMAND lisp run ${CMAKE_CURRENT_SOURCE_DIR}/lib/sequence.lxs ${CMAKE_CURRENT_SOURCE_DIR}/tests/editor_symbol_file_match.lxs)
