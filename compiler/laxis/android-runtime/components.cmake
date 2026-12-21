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

# Decode an independently verified boxed LAXAOT2 image into private RW
# staging words. This target does not load or execute the result.
function(laxis_add_boxed_link_prepare target)
    cmake_parse_arguments(PARSE_ARGV 1 link "" "BOOTSTRAP" "")
    if(link_UNPARSED_ARGUMENTS OR link_KEYWORDS_MISSING_VALUES OR
            NOT IS_ABSOLUTE "${link_BOOTSTRAP}")
        message(FATAL_ERROR "Boxed artifact preparation requires an absolute host BOOTSTRAP")
    endif()
    set(runtime "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
    set(driver "${runtime}/../build-standalone-aot-envelope-assembly.sh")
    file(GLOB link_compiler_inputs CONFIGURE_DEPENDS
        "${runtime}/../integrated/managed/arm64-*.lxs")
    find_program(laxis_link_bash bash REQUIRED)
    set(generated "${CMAKE_CURRENT_BINARY_DIR}/${target}-boxed-link.S")
    add_custom_command(
        OUTPUT "${generated}"
        COMMAND "${laxis_link_bash}" "${driver}" --boxed-link "${link_BOOTSTRAP}" "${generated}"
        DEPENDS "${driver}" "${link_BOOTSTRAP}" ${link_compiler_inputs}
            "${runtime}/native_boxed_relocations.lxs"
        VERBATIM)
    add_library("${target}" STATIC "${generated}" "${runtime}/../standalone-runtime/studio-wire-buffer.S")
    target_link_libraries("${target}" PRIVATE laxis_android_loader_frames)
    set_target_properties("${target}" PROPERTIES LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)
endfunction()

add_library(laxis_android_startup_plan STATIC
    "${CMAKE_CURRENT_LIST_DIR}/startup-plan-generated.S"
    "${CMAKE_CURRENT_LIST_DIR}/startup-plan-limits-generated.S"
    "${CMAKE_CURRENT_LIST_DIR}/startup-plan-transport.c")
target_link_libraries(laxis_android_startup_plan PRIVATE laxis_android_bundle_gate)
set_target_properties(laxis_android_startup_plan PROPERTIES
    LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)

add_library(laxis_android_runtime_bindings STATIC
    "${laxis_standalone}/value-arena.S"
    "${CMAKE_CURRENT_LIST_DIR}/runtime-bindings-generated.S")
target_link_libraries(laxis_android_runtime_bindings PRIVATE c)
set_target_properties(laxis_android_runtime_bindings PROPERTIES
    LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)

add_library(laxis_android_linked_calls STATIC
    "${CMAKE_CURRENT_LIST_DIR}/linked-calls-generated.S"
    "${CMAKE_CURRENT_LIST_DIR}/linked-function-slots.S")
target_link_libraries(laxis_android_linked_calls PRIVATE laxis_android_runtime_bindings)
set_target_properties(laxis_android_linked_calls PROPERTIES
    LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)

add_library(laxis_android_native_callables STATIC
    "${CMAKE_CURRENT_LIST_DIR}/native-callables-generated.S"
    "${CMAKE_CURRENT_LIST_DIR}/native-callable-slots.S")
target_link_libraries(laxis_android_native_callables PRIVATE laxis_android_runtime_bindings m)
set_target_properties(laxis_android_native_callables PROPERTIES
    LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)

add_library(laxis_android_data_activation STATIC
    "${CMAKE_CURRENT_LIST_DIR}/activation-data-generated.S")
target_link_libraries(laxis_android_data_activation PRIVATE laxis_android_runtime_bindings laxis_android_linked_calls laxis_android_native_callables)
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

# ENTRY and IMAGE must be outputs of the caller's verified release pipeline.
# DEPENDS can name its verification stamp or producer target. Do not pass an
# installed APK, mutable workspace paths, or candidate assets here.
function(laxis_generate_owned_startup_catalogue)
    cmake_parse_arguments(PARSE_ARGV 0 catalogue "" "ENTRY;IMAGE;VERIFICATION" "COMPANIONS;DEPENDS")
    if(catalogue_UNPARSED_ARGUMENTS OR catalogue_KEYWORDS_MISSING_VALUES OR
            NOT IS_ABSOLUTE "${catalogue_ENTRY}" OR NOT IS_ABSOLUTE "${catalogue_IMAGE}" OR
            NOT IS_ABSOLUTE "${catalogue_VERIFICATION}")
        message(FATAL_ERROR "Startup catalogue requires absolute ENTRY, IMAGE, and VERIFICATION paths")
    endif()
    set(generator "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/emit-startup-catalogue.py")
    set(generated "${CMAKE_CURRENT_BINARY_DIR}/laxis-startup-catalogue.S")
    set(inputs "${catalogue_ENTRY}" "${catalogue_IMAGE}" "${catalogue_VERIFICATION}")
    set(args)
    foreach(companion IN LISTS catalogue_COMPANIONS)
        if(NOT companion MATCHES "^(src/lib/[A-Za-z0-9_-]+[.]lxs)=(/.+)$")
            message(FATAL_ERROR "Expected a canonical startup companion with an absolute build path")
        endif()
        list(APPEND inputs "${CMAKE_MATCH_2}")
        list(APPEND args --companion "${companion}")
    endforeach()
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_custom_command(
        OUTPUT "${generated}"
        COMMAND "${Python3_EXECUTABLE}" "${generator}" --out "${generated}"
            --entry "${catalogue_ENTRY}" --image "${catalogue_IMAGE}"
            --verification "${catalogue_VERIFICATION}" ${args}
        DEPENDS "${generator}" ${inputs} ${catalogue_DEPENDS}
        VERBATIM)
    laxis_add_owned_startup_catalogue("${generated}")
endfunction()

# Native platform capability for the separate LAXIS interpreter's wall clock.
add_library(laxis_android_timer_clock STATIC
    "${CMAKE_CURRENT_LIST_DIR}/timer-clock-policy-generated.S"
    "${CMAKE_CURRENT_LIST_DIR}/timer-queue-generated.S"
    "${CMAKE_CURRENT_LIST_DIR}/timer-queue.c"
    "${CMAKE_CURRENT_LIST_DIR}/timer-session.c"
    "${CMAKE_CURRENT_LIST_DIR}/timer-clock.c"
    "${CMAKE_CURRENT_LIST_DIR}/event-registry-generated.S"
    "${CMAKE_CURRENT_LIST_DIR}/event-registry.c")
target_link_libraries(laxis_android_timer_clock PRIVATE laxis_android_native_callables c)
set_target_properties(laxis_android_timer_clock PROPERTIES
    LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)

# Isolated execution for a previously linked native test image.
add_library(laxis_android_native_test_session STATIC
    "${CMAKE_CURRENT_LIST_DIR}/native-test-session.c")
target_link_libraries(laxis_android_native_test_session PRIVATE laxis_android_timer_clock)
set_target_properties(laxis_android_native_test_session PROPERTIES
    LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)

# Produce an installable test command from explicitly supplied build inputs.
# This is an offline producer, not Studio's runtime workspace test compiler.
function(laxis_add_native_test_image target)
    cmake_parse_arguments(PARSE_ARGV 1 test "" "BOOTSTRAP;PROJECT_ROOT;TEST_SOURCE" "DEPENDENCIES")
    if(test_UNPARSED_ARGUMENTS OR test_KEYWORDS_MISSING_VALUES OR
            NOT IS_ABSOLUTE "${test_BOOTSTRAP}" OR NOT IS_ABSOLUTE "${test_PROJECT_ROOT}" OR
            NOT IS_ABSOLUTE "${test_TEST_SOURCE}")
        message(FATAL_ERROR "Native test image requires absolute BOOTSTRAP, PROJECT_ROOT and TEST_SOURCE")
    endif()
    foreach(source IN LISTS test_DEPENDENCIES)
        if(NOT IS_ABSOLUTE "${source}")
            message(FATAL_ERROR "Native test dependencies require absolute build paths")
        endif()
    endforeach()
    set(driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-closed-source-assembly.sh")
    set(prelude "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_test.lxs")
    file(GLOB test_compiler_inputs CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-*.lxs")
    find_program(laxis_test_bash bash REQUIRED)
    set(generated "${CMAKE_CURRENT_BINARY_DIR}/${target}-test.S")
    add_custom_command(
        OUTPUT "${generated}"
        COMMAND "${laxis_test_bash}" "${driver}" --boxed-test "${test_PROJECT_ROOT}"
            "${test_BOOTSTRAP}" "${generated}" ${test_DEPENDENCIES} "${test_TEST_SOURCE}"
        DEPENDS "${driver}" "${prelude}" "${test_BOOTSTRAP}" "${test_TEST_SOURCE}"
            ${test_compiler_inputs} ${test_DEPENDENCIES}
        VERBATIM)
    add_executable("${target}" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native-test-main.c" "${generated}")
    target_link_libraries("${target}" PRIVATE laxis_android_native_test_session)
    target_link_options("${target}" PRIVATE -Wl,--no-undefined)
endfunction()

# A build-owned closed-source subset producer. Do not pass an installed or
# mutable workspace application file. No output target is created on its own.
function(laxis_generate_closed_startup target)
    cmake_parse_arguments(PARSE_ARGV 1 startup "" "BOOTSTRAP;ENTRIES" "SOURCES")
    if(startup_UNPARSED_ARGUMENTS OR startup_KEYWORDS_MISSING_VALUES OR
            NOT IS_ABSOLUTE "${startup_BOOTSTRAP}" OR NOT startup_SOURCES)
        message(FATAL_ERROR "Closed startup requires an absolute host BOOTSTRAP and explicit SOURCES")
    endif()
    foreach(source IN LISTS startup_SOURCES)
        if(NOT IS_ABSOLUTE "${source}")
            message(FATAL_ERROR "Closed startup source paths must be absolute")
        endif()
    endforeach()
    if(NOT startup_ENTRIES)
        set(startup_ENTRIES "-")
    endif()
    set(driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-closed-source-assembly.sh")
    file(GLOB compiler_inputs CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-*.lxs")
    find_program(laxis_startup_bash bash REQUIRED)
    set(generated "${CMAKE_CURRENT_BINARY_DIR}/${target}-startup.S")
    add_custom_command(
        OUTPUT "${generated}"
        COMMAND "${laxis_startup_bash}" "${driver}" --startup-data "${startup_ENTRIES}"
            "${startup_BOOTSTRAP}" "${generated}" ${startup_SOURCES}
        DEPENDS "${driver}" "${startup_BOOTSTRAP}" ${compiler_inputs} ${startup_SOURCES}
        VERBATIM)
    add_library("${target}" STATIC "${generated}")
    target_link_libraries("${target}" PRIVATE laxis_android_data_activation)
    set_target_properties("${target}" PROPERTIES LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)
endfunction()

# Separate build-owned seed routine. Call only during authoritative startup
# with the Android-owned workspace descriptor, never during source preview.
function(laxis_generate_workspace_seed target)
    cmake_parse_arguments(PARSE_ARGV 1 seed "FIRST_STAGE;PRODUCTION;OWNED_SERVICES;MIXED_RETENTION;JOINT_RUN;JOINT_CALL_TASK;CONSOLE_ASSETS;SPARSE_QUEUE;SPARSE_QUEUE_AUDIT;SPARSE_QUEUE_RETIRE;SPARSE_QUEUE_SILENT;PROJECT_COMPILE_ONLY;PROJECT_NAMED_COMPILE_ONLY;PROJECT_NAMED_NATIVE_RUN;PROJECT_LINKED_BUILD;CONDITION_SELECTED_RUN;WINDOW_PREVIEW_OWNER;VERIFIED_DEBUG" "BOOTSTRAP;STUDIO_SOURCE;NATIVE_ENTRY" "")
    if(seed_UNPARSED_ARGUMENTS OR seed_KEYWORDS_MISSING_VALUES OR
            NOT IS_ABSOLUTE "${seed_BOOTSTRAP}" OR NOT IS_ABSOLUTE "${seed_STUDIO_SOURCE}")
        message(FATAL_ERROR "Workspace seed requires absolute build-owned BOOTSTRAP and STUDIO_SOURCE paths")
    endif()
    if(seed_MIXED_RETENTION AND (NOT seed_FIRST_STAGE OR NOT seed_PRODUCTION OR NOT seed_OWNED_SERVICES
            OR (seed_CONSOLE_ASSETS AND NOT seed_JOINT_RUN) OR seed_SPARSE_QUEUE OR seed_NATIVE_ENTRY))
        message(FATAL_ERROR "MIXED_RETENTION requires FIRST_STAGE PRODUCTION OWNED_SERVICES; Console assets require JOINT_RUN")
    endif()
    if((seed_PROJECT_COMPILE_ONLY AND seed_PROJECT_NAMED_COMPILE_ONLY)
            OR (seed_PROJECT_NAMED_NATIVE_RUN AND (seed_PROJECT_COMPILE_ONLY OR seed_PROJECT_NAMED_COMPILE_ONLY))
            OR (seed_PROJECT_LINKED_BUILD AND (seed_PROJECT_COMPILE_ONLY OR seed_PROJECT_NAMED_COMPILE_ONLY
                OR seed_PROJECT_NAMED_NATIVE_RUN)))
        message(FATAL_ERROR "Choose one Project profile")
    endif()
    if((seed_PROJECT_COMPILE_ONLY OR seed_PROJECT_NAMED_COMPILE_ONLY OR seed_PROJECT_NAMED_NATIVE_RUN OR seed_PROJECT_LINKED_BUILD)
            AND (NOT seed_JOINT_RUN OR seed_JOINT_CALL_TASK
            OR seed_CONSOLE_ASSETS OR seed_SPARSE_QUEUE))
        message(FATAL_ERROR "Project profiles require the regular joint owner alone")
    endif()
    if(seed_CONDITION_SELECTED_RUN AND (NOT seed_FIRST_STAGE OR NOT seed_PRODUCTION
            OR NOT seed_OWNED_SERVICES OR NOT seed_JOINT_RUN
            OR seed_CONSOLE_ASSETS OR seed_SPARSE_QUEUE OR seed_NATIVE_ENTRY
            OR seed_PROJECT_COMPILE_ONLY OR seed_PROJECT_NAMED_COMPILE_ONLY
            OR seed_PROJECT_NAMED_NATIVE_RUN OR seed_PROJECT_LINKED_BUILD))
        message(FATAL_ERROR "Selected Conditions requires the normal retained joint Run profile")
    endif()
    if(seed_WINDOW_PREVIEW_OWNER AND (NOT seed_JOINT_CALL_TASK OR NOT seed_JOINT_RUN
            OR NOT seed_FIRST_STAGE OR NOT seed_PRODUCTION OR NOT seed_OWNED_SERVICES OR NOT seed_MIXED_RETENTION
            OR seed_CONSOLE_ASSETS OR seed_PROJECT_COMPILE_ONLY OR seed_PROJECT_NAMED_COMPILE_ONLY
            OR seed_PROJECT_NAMED_NATIVE_RUN OR seed_PROJECT_LINKED_BUILD OR seed_SPARSE_QUEUE OR seed_NATIVE_ENTRY))
        message(FATAL_ERROR "WINDOW_PREVIEW_OWNER requires the separate plain retained joint/tasks profile")
    endif()
    if(seed_VERIFIED_DEBUG AND NOT seed_WINDOW_PREVIEW_OWNER)
        message(FATAL_ERROR "VERIFIED_DEBUG requires the retained joint/tasks Window Preview owner")
    endif()
    if(seed_JOINT_CALL_TASK AND NOT seed_JOINT_RUN)
        message(FATAL_ERROR "JOINT_CALL_TASK requires the compiled Studio joint Run owner")
    endif()
    if(seed_JOINT_RUN AND NOT seed_MIXED_RETENTION)
        message(FATAL_ERROR "JOINT_RUN requires the verified MIXED_RETENTION production profile")
    endif()
    if(seed_OWNED_SERVICES AND (NOT seed_PRODUCTION OR (seed_CONSOLE_ASSETS AND NOT seed_JOINT_RUN) OR seed_SPARSE_QUEUE))
        message(FATAL_ERROR "OWNED_SERVICES requires PRODUCTION; Console assets require JOINT_RUN")
    endif()
    if(seed_SPARSE_QUEUE_SILENT AND NOT seed_SPARSE_QUEUE_RETIRE)
        message(FATAL_ERROR "SPARSE_QUEUE_SILENT requires explicit SPARSE_QUEUE_RETIRE")
    endif()
    if(seed_SPARSE_QUEUE_RETIRE AND NOT seed_SPARSE_QUEUE_AUDIT)
        message(FATAL_ERROR "SPARSE_QUEUE_RETIRE requires explicit SPARSE_QUEUE_AUDIT")
    endif()
    if(seed_SPARSE_QUEUE_AUDIT AND NOT seed_SPARSE_QUEUE)
        message(FATAL_ERROR "SPARSE_QUEUE_AUDIT requires explicit SPARSE_QUEUE")
    endif()
    if(seed_SPARSE_QUEUE AND (NOT seed_PRODUCTION OR seed_CONSOLE_ASSETS))
        message(FATAL_ERROR "SPARSE_QUEUE is currently an explicit stock-Console PRODUCTION profile")
    endif()
    if(seed_CONSOLE_ASSETS AND NOT seed_PRODUCTION)
        message(FATAL_ERROR "CONSOLE_ASSETS requires FIRST_STAGE PRODUCTION")
    endif()
    set(driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-native-workspace-seed-assembly.sh")
    set(policy "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/workspace_seed_policy.lxs")
    file(GLOB seed_compiler_inputs CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-*.lxs")
    find_program(laxis_seed_bash bash REQUIRED)
    set(generated "${CMAKE_CURRENT_BINARY_DIR}/${target}-seed.S")
    set(seed_sources "")
    if(seed_FIRST_STAGE)
        set(profile --first-stage)
        set(stage_policy "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_first_stage.lxs")
    endif()
    if(seed_PRODUCTION OR seed_NATIVE_ENTRY)
        if(NOT seed_FIRST_STAGE OR (seed_PRODUCTION AND seed_NATIVE_ENTRY))
            message(FATAL_ERROR "Native launch requires FIRST_STAGE and exactly one entry mode")
        endif()
        if(seed_PRODUCTION)
            set(profile --production-launch)
            if(seed_OWNED_SERVICES)
                set(profile --production-owned-services)
            endif()
            if(seed_MIXED_RETENTION)
                set(profile --production-mixed-retention)
                list(APPEND stage_policy
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../studio_mixed_worker_retention_emitter.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_sparse_owner_storage.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_sparse_live_owner.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_worker_reservation.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_worker_retained_row.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_worker_cleanup_handoff.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_worker_cleanup_pump.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_worker_cleanup_admission.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_worker_cleanup_pool.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_worker_mixed_retention.lxs")
            endif()
            if(seed_JOINT_RUN)
                set(profile --production-joint-run)
            endif()
            if(seed_JOINT_CALL_TASK)
                set(profile --production-joint-run-and-tasks)
                if(NOT seed_CONSOLE_ASSETS)
                    list(APPEND stage_policy
                        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-studio-console-window-emitter.lxs"
                        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_console_window_state.lxs"
                        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_console_window_resource.lxs"
                        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_console_window_calls.lxs"
                        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_console_window_poll.lxs"
                        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_console_window_bindings.lxs"
                        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_console_window_fifo.lxs"
                        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_console_window_buttons.lxs"
                        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_console_window_input.lxs"
                        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_console_window_input.lxs"
                        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../standalone-runtime/mobile-window-dispatch.lxs")
                endif()
            endif()
            if(seed_CONSOLE_ASSETS)
                if(seed_JOINT_RUN)
                    list(APPEND profile --with-owned-console-assets)
                    list(APPEND stage_policy
                        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/arm64_studio_owned_console_assets.lxs"
                        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_studio_console_asset_owner.lxs"
                        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_console_asset_lease.lxs"
                        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_console_owned_assets.lxs"
                        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_console_owned_asset_route.lxs")
                else()
                    set(profile --production-console-assets)
                endif()
                list(APPEND stage_policy
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-standalone-ppm-assembly.sh"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../standalone-runtime/ppm-codec.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_canvas_ppm.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_canvas_ppm_asset.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_canvas_png_asset.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../standalone-runtime/png-header.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../standalone-runtime/png-chunks.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../standalone-runtime/deflate-stored.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../standalone-runtime/deflate-fixed.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../standalone-runtime/deflate-dynamic.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../standalone-runtime/png-rgb8-unfilter.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../standalone-runtime/png-rgb8-decode.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_console_compact_root.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_project_switch_cache.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_canvas_asset_scope.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_console_asset_worker.lxs")
            endif()
            list(APPEND stage_policy
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_macro_worker.lxd"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_worker_coordinator.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_worker_transport.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_worker_result.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_wiki_result_transfer.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_wiki_catalogue_owner.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../lib/wiki-entries.lxd"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../lib/wiki-terms.lxd"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_worker_call.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_worker_environment.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_worker_batch.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_worker_program.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_studio_console_owner.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_checkpoint_owned.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_checkpoint_conditions.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_checkpoint_dispatch.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_checkpoint_serial_guard.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_checkpoint_shared.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_checkpoint_worker_receipt.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_checkpoint_worker_capture.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_checkpoint_worker_prepare.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_checkpoint_worker_collect.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_checkpoint_worker_dispatch.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_checkpoint_parent.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_checkpoint_batch.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-worker-reservation-abi.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_checkpoint_console.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/timer_condition_literals.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/checkpoint_condition_literals.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_timer_event_layout.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_heap_mark.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_heap_roots.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_heap_temporary_ledger.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_worker_bindings.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_runtime_worker.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_runtime_worker.lxd"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_runtime_output.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_runtime_test.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_runtime_debug.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_debug_breakpoint_store.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/arm64_worker_platform.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_macro_inspect.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_boxed_selection_preview.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_boxed_selection_catalogue.lxd"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_refactor_refresh.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_refactor_function_lease.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_refactor_function_authority.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_refactor_function_wire.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_refactor_method_scope.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_refactor_class_scope.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../ide/editor-refactor-class.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../android/app/src/main/assets/docs/editor-refactor-class-native.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../ide/editor-refactor-method.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../android/app/src/main/assets/docs/editor-refactor-method-native.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-studio-method-bindings.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../ide/editor-refactor.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../android/app/src/main/assets/docs/editor-refactor-native.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_voice_words.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_voice_preview.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_structure_selection.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_structure_wrap.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_structure_move.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_diagnostic_facts.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_diagnostic_bindings.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_diagnostic_calls.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_diagnostic_expressions.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_diagnostic_ranges.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_diagnostic_document.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_diagnostic_snapshot.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_diagnostic_route.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_active_membership.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../android/app/src/main/assets/docs/editor-voice-code-native.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../phase-expansion.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../interpreter/laxis-interpreter.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-alien-native.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../lib/alien-git.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../ide/alien-git-scoped-merge.lxs")
        elseif(IS_ABSOLUTE "${seed_NATIVE_ENTRY}")
            set(profile --native-launch "${seed_NATIVE_ENTRY}")
        else()
            message(FATAL_ERROR "Explicit NATIVE_ENTRY must be an absolute build path")
        endif()
        set(workspace_enum "${CMAKE_CURRENT_BINARY_DIR}/${target}-workspace-enumeration.S")
        set(workspace_enum_driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-studio-source-reader-assembly.sh")
        add_custom_command(
            OUTPUT "${workspace_enum}"
            COMMAND "${laxis_seed_bash}" "${workspace_enum_driver}" --workspace-enumeration "${seed_BOOTSTRAP}" "${workspace_enum}"
            DEPENDS "${workspace_enum_driver}" "${seed_BOOTSTRAP}" ${seed_compiler_inputs}
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-workspace-enumeration.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-workspace-read-owner.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_managed_console_capture.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-studio-workspace-read-owner-emitter.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-workspace-write-owner.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-studio-workspace-write-owner-emitter.lxs"
            VERBATIM)
        list(APPEND seed_sources "${workspace_enum}")
        set(launch_source_owner "${CMAKE_CURRENT_BINARY_DIR}/${target}-launch-source-owner.S")
        set(launch_source_driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-studio-source-reader-assembly.sh")
        set(launch_source_profile --launch-source-owner)
        if(seed_OWNED_SERVICES)
            set(launch_source_profile --launch-source-owner-owned-services)
        endif()
        add_custom_command(
            OUTPUT "${launch_source_owner}"
            COMMAND "${laxis_seed_bash}" "${launch_source_driver}" ${launch_source_profile} "${seed_BOOTSTRAP}" "${launch_source_owner}"
            DEPENDS "${launch_source_driver}" "${seed_BOOTSTRAP}" ${seed_compiler_inputs}
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-launch-source-owner.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-launch-request-owner.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-launch-boot-owner.lxs"
            VERBATIM)
        list(APPEND seed_sources "${launch_source_owner}")
        set(studio_allocator "studio_owner")
        set(studio_owner_mode --studio-session-owner)
        if(seed_SPARSE_QUEUE)
            set(profile --production-sparse-queue)
            if(seed_SPARSE_QUEUE_AUDIT)
                set(profile --production-sparse-queue-audit)
                if(seed_SPARSE_QUEUE_RETIRE)
                    set(profile --production-sparse-queue-retire)
                    if(seed_SPARSE_QUEUE_SILENT)
                        set(profile --production-sparse-queue-silent)
                    endif()
                endif()
                foreach(unit IN ITEMS native_heap_sparse_mark studio_sparse_reachability)
                    list(APPEND stage_policy "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/${unit}.lxs")
                endforeach()
            endif()
            set(studio_allocator "studio_sparse_owner")
            set(studio_owner_mode --sparse-studio-session-owner)
            foreach(unit IN ITEMS owner_storage queue_ranges queue_boxes worker_transfer worker_graph live_owner)
                list(APPEND stage_policy "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_sparse_${unit}.lxs")
            endforeach()
        endif()
        list(APPEND stage_policy "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_sparse_runtime_disabled.lxs")
        # Keep standard and sparse owner/seed pairs separate, including
        # their private backing and all lifecycle hooks.
        get_property(owner_allocator DIRECTORY PROPERTY LAXIS_STUDIO_OWNER_ALLOCATOR)
        if(owner_allocator AND NOT owner_allocator STREQUAL studio_allocator)
            message(FATAL_ERROR "Use a separate build directory for the sparse Studio owner profile")
        endif()
        set_property(DIRECTORY PROPERTY LAXIS_STUDIO_OWNER_ALLOCATOR "${studio_allocator}")
        set(project_seed_profile ordinary)
        if(seed_PROJECT_COMPILE_ONLY)
            set(project_seed_profile compile-only)
        elseif(seed_PROJECT_NAMED_COMPILE_ONLY)
            set(project_seed_profile named-compile-only)
        elseif(seed_PROJECT_NAMED_NATIVE_RUN)
            set(project_seed_profile named-native-run)
        elseif(seed_PROJECT_LINKED_BUILD)
            set(project_seed_profile linked-build)
        endif()
        get_property(project_profile_previous DIRECTORY PROPERTY LAXIS_STUDIO_PROJECT_PROFILE)
        if(project_profile_previous AND NOT project_profile_previous STREQUAL project_seed_profile)
            message(FATAL_ERROR "Use a separate build directory for the optional Project profile")
        endif()
        set_property(DIRECTORY PROPERTY LAXIS_STUDIO_PROJECT_PROFILE "${project_seed_profile}")
        if(seed_JOINT_RUN)
            set(studio_owner_mode --joint-studio-session-owner)
            set(joint_session_owner_input "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_session_joint_run.lxs")
            list(APPEND stage_policy "${joint_session_owner_input}")
        endif()
        if(seed_PROJECT_COMPILE_ONLY OR seed_PROJECT_NAMED_COMPILE_ONLY OR seed_PROJECT_NAMED_NATIVE_RUN OR seed_PROJECT_LINKED_BUILD)
            set(studio_owner_mode --joint-project-compile-only-session-owner)
            set(project_runtime "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
            set(project_compiler_root "${project_runtime}/..")
            set(project_tool_profile "${project_seed_profile}")
            if(seed_PROJECT_NAMED_NATIVE_RUN)
                set(project_tool_profile named-compile-only)
                list(APPEND profile --with-project-named-native-run)
            elseif(seed_PROJECT_LINKED_BUILD)
                list(APPEND profile --with-project-linked-build)
                list(APPEND stage_policy
                    "${project_runtime}/studio_project_linked_build_route.lxs"
                    "${project_runtime}/../../../ide/project-linked-build.lxs")
            else()
                list(APPEND profile --with-project-compile-only)
            endif()
            set(project_runtime_inputs "")
            foreach(unit controller transfer pair child retained stage)
                list(APPEND project_runtime_inputs "${project_runtime}/native_project_compiler_${unit}.lxs")
            endforeach()
            if(seed_PROJECT_NAMED_COMPILE_ONLY OR seed_PROJECT_NAMED_NATIVE_RUN)
                foreach(unit child_argument stage lease packet forward_frame run)
                    list(APPEND project_runtime_inputs "${project_runtime}/native_project_named_${unit}.lxs")
                endforeach()
            elseif(seed_PROJECT_LINKED_BUILD)
                list(APPEND project_runtime_inputs
                    "${project_runtime}/native_project_linked_catalogue_child.lxs"
                    "${project_runtime}/native_project_linked_build_stage.lxs"
                    "${project_runtime}/native_project_linked_build_boxed.lxs")
            else()
                list(APPEND project_runtime_inputs
                    "${project_runtime}/native_project_compiler_events.lxs"
                    "${project_runtime}/native_managed_aot_action.lxs"
                    "${project_runtime}/native_managed_aot_set.lxs"
                    "${project_compiler_root}/standalone-runtime/studio-aot-envelope.lxs")
            endif()
            file(GLOB_RECURSE project_compiler_inputs CONFIGURE_DEPENDS
                "${project_compiler_root}/integrated/*.lxs")
            list(APPEND project_compiler_inputs
                "${project_compiler_root}/tests/aot-compact-owner.lxs"
                "${project_compiler_root}/tests/aot-compact-owner-catalogue.lxd")
            if(seed_PROJECT_NAMED_COMPILE_ONLY OR seed_PROJECT_NAMED_NATIVE_RUN)
                foreach(catalogue ordinary named)
                    list(APPEND project_compiler_inputs
                        "${project_compiler_root}/integrated/managed/arm64-project-${catalogue}-compiler-catalogue.lxd")
                endforeach()
            endif()
            foreach(project_lane compiler stage)
                set(project_assembly "${CMAKE_CURRENT_BINARY_DIR}/${target}-project-${project_lane}.S")
                add_custom_command(
                    OUTPUT "${project_assembly}"
                    COMMAND "${laxis_seed_bash}" "${driver}" "--project-${project_tool_profile}-${project_lane}"
                            "${seed_BOOTSTRAP}" "${project_assembly}"
                    DEPENDS "${driver}" "${seed_BOOTSTRAP}" ${project_compiler_inputs} ${project_runtime_inputs}
                    VERBATIM)
                list(APPEND seed_sources "${project_assembly}")
            endforeach()
        endif()
        if(seed_JOINT_RUN AND NOT (seed_CONSOLE_ASSETS
                OR seed_PROJECT_COMPILE_ONLY OR seed_PROJECT_NAMED_COMPILE_ONLY
                OR seed_PROJECT_NAMED_NATIVE_RUN))
            list(APPEND profile --with-stock-project-module-set)
            list(APPEND stage_policy
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_project_linked_test.lxs")
            set(module_set_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/..")
            file(GLOB_RECURSE module_set_compiler_inputs CONFIGURE_DEPENDS
                "${module_set_root}/integrated/*.lxs")
            set(module_set_assembly "${CMAKE_CURRENT_BINARY_DIR}/${target}-project-module-set.S")
            add_custom_command(
                OUTPUT "${module_set_assembly}"
                COMMAND "${laxis_seed_bash}" "${driver}" --project-module-set-compiler
                        "${seed_BOOTSTRAP}" "${module_set_assembly}"
                DEPENDS "${driver}" "${seed_BOOTSTRAP}" ${module_set_compiler_inputs}
                    "${module_set_root}/tests/aot-compact-owner.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_project_module_assertion_scope.lxs"
                VERBATIM)
            list(APPEND seed_sources "${module_set_assembly}")
            set(managed_console_runtime "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
            set(managed_console_compiler "${CMAKE_CURRENT_BINARY_DIR}/${target}-managed-console-compiler.S")
            set(managed_console_owner "${CMAKE_CURRENT_BINARY_DIR}/${target}-managed-console-owner.S")
            add_custom_command(
                OUTPUT "${managed_console_compiler}"
                COMMAND "${laxis_seed_bash}" "${driver}" --managed-console-compact-compiler
                        "${seed_BOOTSTRAP}" "${managed_console_compiler}"
                DEPENDS "${driver}" "${seed_BOOTSTRAP}" ${module_set_compiler_inputs}
                    "${module_set_root}/tests/aot-compact-owner.lxs"
                    "${module_set_root}/tests/aot-compact-owner-catalogue.lxd"
                VERBATIM)
            add_custom_command(
                OUTPUT "${managed_console_owner}"
                COMMAND "${laxis_seed_bash}" "${driver}" --managed-console-owner-assembly
                        "${seed_BOOTSTRAP}" "${managed_console_owner}"
                DEPENDS "${driver}" "${seed_BOOTSTRAP}" ${module_set_compiler_inputs}
                    "${module_set_root}/integrated/load-compiler.lxs"
                    "${managed_console_runtime}/native_managed_aot_frame.lxs"
                    "${managed_console_runtime}/native_managed_console_named_frame.lxs"
                    "${managed_console_runtime}/native_managed_console_named_owner.lxs"
                    "${managed_console_runtime}/native_managed_console_named_roots.lxs"
                    "${managed_console_runtime}/native_managed_console_named_selector.lxs"
                    "${managed_console_runtime}/native_managed_console_named_verify.lxs"
                    "${managed_console_runtime}/native_managed_console_named_saved.lxs"
                    "${managed_console_runtime}/native_managed_console_verify.lxs"
                    "${managed_console_runtime}/native_managed_console_replay.lxs"
                    "${managed_console_runtime}/native_managed_console_project.lxs"
                    "${managed_console_runtime}/native_managed_console_publish.lxs"
                VERBATIM)
            list(APPEND seed_sources "${managed_console_compiler}" "${managed_console_owner}")
            list(APPEND stage_policy
                "${managed_console_runtime}/native_managed_console_selection.lxs"
                "${managed_console_runtime}/native_studio_console_compiled_load.lxs")
        endif()
        set(condition_owner_inputs "")
        if(seed_CONDITION_SELECTED_RUN)
            set(studio_owner_mode --joint-condition-session-owner)
            list(APPEND profile --with-condition-selected-run)
            set(condition_runtime "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
            set(condition_compiler "${condition_runtime}/../integrated")
            set(condition_owner_inputs
                "${condition_runtime}/studio_session_condition_selected.lxs")
            file(GLOB_RECURSE condition_compiler_inputs CONFIGURE_DEPENDS
                "${condition_compiler}/*.lxs")
            file(GLOB condition_runtime_inputs CONFIGURE_DEPENDS
                "${condition_runtime}/native_boxed_condition_*.lxs")
            list(APPEND condition_runtime_inputs
                "${condition_runtime}/studio_boxed_selection_catalogue.lxd"
                "${condition_runtime}/native_boxed_restart_image.lxs"
                "${condition_runtime}/native_boxed_restart_imports.lxs"
                "${condition_runtime}/native_owner_sealed_resource.lxs")
            list(APPEND stage_policy
                "${condition_runtime}/studio_condition_selected_source.lxs"
                "${condition_compiler}/boxed-condition-profile.lxs")
            foreach(unit compiler metadata activation runtime)
                set(condition_assembly "${CMAKE_CURRENT_BINARY_DIR}/${target}-condition-${unit}.S")
                add_custom_command(
                    OUTPUT "${condition_assembly}"
                    COMMAND "${laxis_seed_bash}" "${driver}" "--condition-${unit}-object"
                            "${seed_BOOTSTRAP}" "${condition_assembly}"
                    DEPENDS "${driver}" "${seed_BOOTSTRAP}" ${condition_compiler_inputs} ${condition_runtime_inputs}
                    VERBATIM)
                list(APPEND seed_sources "${condition_assembly}")
            endforeach()
        endif()
        set(preview_seed_profile ordinary)
        set(preview_owner_inputs "")
        if(seed_WINDOW_PREVIEW_OWNER)
            set(preview_seed_profile preview-owner)
            set(studio_owner_mode --joint-window-preview-session-owner)
            if(seed_CONDITION_SELECTED_RUN)
                list(APPEND studio_owner_mode --with-conditions)
            endif()
            list(APPEND profile --with-window-preview-owner)
            list(APPEND preview_owner_inputs
                "${driver}"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_project_compiler_stage.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_session_preview_layout.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_console_window_preview_lease.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_console_window_preview_lifecycle.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_session_preview_attachment.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_session_preview_selected.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_session_preview_requests.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_console_window_state.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_console_window_preview_frame.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_console_window_preview_input.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../standalone-runtime/mobile-window-frame.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-studio-window-preview-frame-request.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-studio-window-preview-frame-payload.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-studio-window-preview-input-payload.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../standalone-runtime/mobile-window-dispatch.lxs")
            list(APPEND stage_policy
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-studio-window-preview-ingress-shims.lxs")
        endif()
        get_property(preview_profile_previous DIRECTORY PROPERTY LAXIS_STUDIO_WINDOW_PREVIEW_PROFILE)
        if(preview_profile_previous AND NOT preview_profile_previous STREQUAL preview_seed_profile)
            message(FATAL_ERROR "Use a separate build directory for the optional Window Preview owner profile")
        endif()
        set_property(DIRECTORY PROPERTY LAXIS_STUDIO_WINDOW_PREVIEW_PROFILE "${preview_seed_profile}")
        set(owner_assembly "${CMAKE_CURRENT_BINARY_DIR}/${target}-session-owner.S")
        set(owner_driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-studio-request-json-assembly.sh")
        add_custom_command(
            OUTPUT "${owner_assembly}"
            COMMAND "${laxis_seed_bash}" "${owner_driver}" ${studio_owner_mode} "${seed_BOOTSTRAP}" "${owner_assembly}"
            DEPENDS "${owner_driver}" "${seed_BOOTSTRAP}" ${seed_compiler_inputs}
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_timer_event_layout.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_session_owner.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-console-transcript-owner.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-console-transcript-wire-lease.lxs"
                ${joint_session_owner_input} ${preview_owner_inputs} ${condition_owner_inputs}
            VERBATIM)
        list(APPEND seed_sources "${owner_assembly}")
        list(APPEND stage_policy "${seed_NATIVE_ENTRY}"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_launch.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_owner_storage.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_circular_cons_calls.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_deque.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_linear_sequences.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_priority_queue.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_ordered_tree.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_set.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_text_lines.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_stack_trace.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_trie.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_value_introspection.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_resource_types.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_semaphore.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_lazy_builder.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_lazy_sequences.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_shared_lazy_array.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_canvas.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_canvas_conditions.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_scalar_math.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_sequence_primitives.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_text_values.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_request_sha256.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_debug_source_fingerprint.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_debug_source_fingerprint_owner.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_function_metadata.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_record_apply.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_restart_transfer.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_grapheme_ranges.lxd"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_graph.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_doubly_linked_list.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_dictionary_pairs.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/arm64_real_power_kernel.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../circular_index_policy.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../native_circular_cons.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../lib/collections.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_scalar_file_build.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_scalar_inspect.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_project_run_inputs.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_scalar_run.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_boxed_run_source.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_native_task.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_project_dependency.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../lib/laxon.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-layout-designer.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-layout-edits.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-device-actions.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_project_test.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-test-explorer-discovery.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-test-explorer-run.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-test-explorer-named.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-test-explorer-wire.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../android/app/src/main/assets/docs/editor-test-explorer-native.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_project_export.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_live_source_inputs.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../android/app/src/main/assets/docs/standalone-app-plan.lxs")
        set(reply "${CMAKE_CURRENT_BINARY_DIR}/${target}-reply.S")
        set(reply_driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-studio-request-json-assembly.sh")
        add_custom_command(
            OUTPUT "${reply}"
            COMMAND "${laxis_seed_bash}" "${reply_driver}" "${seed_BOOTSTRAP}" "${reply}"
            DEPENDS "${reply_driver}" "${seed_BOOTSTRAP}" ${seed_compiler_inputs}
                "${laxis_standalone}/studio-json-model.lxs" "${laxis_standalone}/studio-json-text.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-request-json.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-json-text-view.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_render_scope.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-console-transcript-render.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-console-transcript-owner.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-console-transcript-wire-lease.lxs"
                "${laxis_standalone}/studio-json-stream.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_query_input.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-init-check.lxs"
            VERBATIM)
        set(json_owner "${CMAKE_CURRENT_BINARY_DIR}/${target}-json-owner.S")
        add_custom_command(
            OUTPUT "${json_owner}"
            COMMAND "${laxis_seed_bash}" "${reply_driver}" --studio-json-owner "${seed_BOOTSTRAP}" "${json_owner}"
            DEPENDS "${reply_driver}" "${seed_BOOTSTRAP}" ${seed_compiler_inputs}
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_json_owner.lxs"
            VERBATIM)
        list(APPEND seed_sources "${reply}" "${json_owner}" "${laxis_standalone}/studio-wire-buffer.S")
        set(source_reader "${CMAKE_CURRENT_BINARY_DIR}/${target}-source-reader.S")
        set(source_reader_driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-studio-source-reader-assembly.sh")
        add_custom_command(
            OUTPUT "${source_reader}"
            COMMAND "${laxis_seed_bash}" "${source_reader_driver}" "${seed_BOOTSTRAP}" "${source_reader}"
            DEPENDS "${source_reader_driver}" "${seed_BOOTSTRAP}" ${seed_compiler_inputs}
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-studio-scalar-owner-emitter.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-source-reader.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-completion-spans.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native-decimal-reader.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-layout-adaptive-count.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../lib/laxon-strings.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../lib/laxon-numbers.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-memory-policy.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-memory-owner.lxs"
            VERBATIM)
        list(APPEND seed_sources "${source_reader}")
        if(seed_PRODUCTION)
            set(active_probe "${CMAKE_CURRENT_BINARY_DIR}/${target}-active-probe.S")
            add_custom_command(
                OUTPUT "${active_probe}"
                COMMAND "${laxis_seed_bash}" "${source_reader_driver}" --active-probe "${seed_BOOTSTRAP}" "${active_probe}"
                DEPENDS "${source_reader_driver}" "${seed_BOOTSTRAP}" ${seed_compiler_inputs}
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_workspace_active_probe.lxs"
                VERBATIM)
            list(APPEND seed_sources "${active_probe}")
            set(voice_lexer "${CMAKE_CURRENT_BINARY_DIR}/${target}-voice-lexer.S")
            add_custom_command(
                OUTPUT "${voice_lexer}"
                COMMAND "${laxis_seed_bash}" "${source_reader_driver}" --voice-lexer "${seed_BOOTSTRAP}" "${voice_lexer}"
                DEPENDS "${source_reader_driver}" "${seed_BOOTSTRAP}" ${seed_compiler_inputs}
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_voice_lexer.lxs"
                VERBATIM)
            set(structure_spans "${CMAKE_CURRENT_BINARY_DIR}/${target}-structure-spans.S")
            add_custom_command(
                OUTPUT "${structure_spans}"
                COMMAND "${laxis_seed_bash}" "${source_reader_driver}" --structure-spans "${seed_BOOTSTRAP}" "${structure_spans}"
                DEPENDS "${source_reader_driver}" "${seed_BOOTSTRAP}" ${seed_compiler_inputs}
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_structure_spans.lxs"
                VERBATIM)
            list(APPEND seed_sources "${voice_lexer}" "${structure_spans}")
        endif()

        # The inspector is compiled from the same LAXIS declarations used
        # by the interpreter; it is not an alternate implementation.
        set(watch_entry "${CMAKE_CURRENT_BINARY_DIR}/${target}-interpreter-watch.S")
        set(watch_driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-studio-interpreter-watch-assembly.sh")
        add_custom_command(
            OUTPUT "${watch_entry}"
            COMMAND "${laxis_seed_bash}" "${watch_driver}" "${seed_BOOTSTRAP}" "${watch_entry}"
            DEPENDS "${watch_driver}" "${seed_BOOTSTRAP}" ${seed_compiler_inputs}
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../interpreter/laxis-interpreter.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-debug-watch-owner.lxs"
            VERBATIM)
        set(scalar_owner "${CMAKE_CURRENT_BINARY_DIR}/${target}-scalar-owner.S")
        add_custom_command(
            OUTPUT "${scalar_owner}"
            COMMAND "${laxis_seed_bash}" "${source_reader_driver}" --scalar-owner "${seed_BOOTSTRAP}" "${scalar_owner}"
            DEPENDS "${source_reader_driver}" "${seed_BOOTSTRAP}" ${seed_compiler_inputs}
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-scalar-owner.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-studio-scalar-owner-emitter.lxs"
            VERBATIM)
        list(APPEND seed_sources "${scalar_owner}")
        list(APPEND seed_sources "${watch_entry}")

        if(seed_PRODUCTION)
            set(stock_test "${CMAKE_CURRENT_BINARY_DIR}/${target}-stock-test.S")
            set(stock_driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-studio-stock-test-assembly.sh")
            set(stock_test_profile)
            if(seed_OWNED_SERVICES)
                set(stock_test_profile --owned-services)
            endif()
            add_custom_command(
                OUTPUT "${stock_test}"
                COMMAND "${laxis_seed_bash}" "${stock_driver}" ${stock_test_profile} "${seed_BOOTSTRAP}"
                    "${seed_STUDIO_SOURCE}" "${stock_test}"
                DEPENDS "${stock_driver}" "${seed_BOOTSTRAP}" "${seed_STUDIO_SOURCE}" ${seed_compiler_inputs}
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-closed-source-assembly.sh"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_test.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_stock_test_source.lxs"
                    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-stock-test-owner.lxs"
                VERBATIM)
            list(APPEND seed_sources "${stock_test}")
        endif()

        set(preferences "${CMAKE_CURRENT_BINARY_DIR}/${target}-preferences.S")
        set(pref_driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-studio-layout-preferences-assembly.sh")
        add_custom_command(
            OUTPUT "${preferences}"
            COMMAND "${laxis_seed_bash}" "${pref_driver}" "${seed_BOOTSTRAP}" "${preferences}"
            DEPENDS "${pref_driver}" "${seed_BOOTSTRAP}" ${seed_compiler_inputs}
                "${laxis_standalone}/layout-tree.lxs" "${laxis_standalone}/layout-text.lxs"
                "${laxis_standalone}/layout-numeric.lxs"
                "${laxis_standalone}/layout-manifest.lxs" "${laxis_standalone}/layout-schema.lxs"
                "${laxis_standalone}/layout-schema-catalog.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../android/app/src/main/assets/studio.lxs"
                "${laxis_standalone}/layout-token-pack.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/layout-preferences.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/layout-preferences-apply.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-preference-binding.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-preference-reader.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-document-projection.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-agent-goal-view.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-agent-checkpoint-scan.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-agent-checkpoint-goal.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-agent-catalog-current.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-agent-memory-history.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-agent-memory-view.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-layout-compare.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-agent-data.lxs"
            VERBATIM)
        add_library("${target}_preferences" STATIC "${preferences}"
            "${laxis_standalone}/layout-lex-driver.S" "${laxis_standalone}/studio-layout-lex-generated.S"
            "${laxis_standalone}/layout-lexeme.S" "${laxis_standalone}/layout-token-cursor.S" "${laxis_standalone}/layout-token-buffer.S")
        target_compile_definitions("${target}_preferences" PRIVATE lisp_entry=laxis_studio_preference_lex_entry)
        target_link_libraries("${target}_preferences" PRIVATE laxis_android_native_callables)
        set_target_properties("${target}_preferences" PROPERTIES POSITION_INDEPENDENT_CODE ON)
    endif()
    if(seed_MIXED_RETENTION AND seed_OWNED_SERVICES)
        list(APPEND profile --with-native-random)
        set(random_owner "${CMAKE_CURRENT_BINARY_DIR}/${target}-studio-random.S")
        set(random_driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-native-callables-assembly.sh")
        add_custom_command(
            OUTPUT "${random_owner}"
            COMMAND "${laxis_seed_bash}" "${random_driver}" --studio-random "${seed_BOOTSTRAP}" "${random_owner}"
            DEPENDS "${random_driver}" "${seed_BOOTSTRAP}" ${seed_compiler_inputs}
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_bigint_random.lxs"
            VERBATIM)
        list(APPEND seed_sources "${random_owner}")
        list(APPEND stage_policy "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_studio_random_lazy.lxs")
    endif()
    if(seed_JOINT_CALL_TASK AND NOT seed_CONSOLE_ASSETS)
        list(APPEND profile --with-retained-console-roots --with-retained-console-collect)
        list(APPEND stage_policy
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_heap_collect_rooted.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_heap_collect_request.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_retained_heap_input.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_retained_console_heap_dispatch.lxs")
    endif()
    if(seed_VERIFIED_DEBUG)
        # Keep the generated seed and its hidden native companions in one
        # target. No fixture, unverified owner, or trace object is linked.
        list(APPEND profile --with-debug-verified-activation-replay)
        list(APPEND stage_policy
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_debug_proof_coordinator.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_debug_verified_owner_route.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio_debug_verified_live.lxs")
        set(debug_callable_driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-native-callables-assembly.sh")
        set(debug_owner_driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-standalone-aot-envelope-assembly.sh")
        file(GLOB debug_runtime_sources CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_debug_*.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_closed_library_*.lxs")
        foreach(unit IN ITEMS debug-compile-boxed-bridge-data debug-compile-owner-retained-activation-data closed-library-activation)
            set(debug_assembly "${CMAKE_CURRENT_BINARY_DIR}/${target}-${unit}.lxd")
            set(debug_driver "${debug_owner_driver}")
            if(unit STREQUAL "debug-compile-boxed-bridge-data")
                set(debug_driver "${debug_callable_driver}")
            endif()
            add_custom_command(
                OUTPUT "${debug_assembly}"
                COMMAND "${laxis_seed_bash}" "${debug_driver}" "--${unit}" "${seed_BOOTSTRAP}" "${debug_assembly}"
                DEPENDS "${debug_driver}" "${seed_BOOTSTRAP}" ${seed_compiler_inputs} ${debug_runtime_sources}
                VERBATIM)
            set_source_files_properties("${debug_assembly}" PROPERTIES
                LANGUAGE ASM COMPILE_OPTIONS "-x;assembler;-Qunused-arguments")
            list(APPEND seed_sources "${debug_assembly}")
            list(APPEND verified_debug_assembly "${debug_assembly}")
        endforeach()
    endif()
    add_custom_command(
        OUTPUT "${generated}"
        COMMAND "${laxis_seed_bash}" "${driver}" ${profile} "${seed_BOOTSTRAP}" "${seed_STUDIO_SOURCE}" "${generated}"
        DEPENDS "${driver}" "${policy}" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/workspace_seed_scan.lxs" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/workspace_seed_publish.lxs" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../standalone-runtime/ppm-codec.lxs" ${stage_policy} "${seed_BOOTSTRAP}" "${seed_STUDIO_SOURCE}" ${seed_compiler_inputs}
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-console-transcript-policy.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-console-transcript-adapter.lxs"
        VERBATIM)
    # The production seed generator verifies its output is self-contained
    # assembly. Avoid Clang's second, seed-sized preprocessor spool.
    if(seed_PRODUCTION AND ANDROID AND CMAKE_ASM_COMPILER_ID STREQUAL "Clang")
        set_source_files_properties("${generated}" PROPERTIES
            COMPILE_OPTIONS "-x;assembler;-Qunused-arguments")
    endif()
    add_library("${target}" STATIC "${generated}" ${seed_sources})
    if(seed_VERIFIED_DEBUG)
        set_property(TARGET "${target}" PROPERTY LAXIS_VERIFIED_DEBUG_ASSEMBLY "${verified_debug_assembly}")
    endif()
    if(seed_WINDOW_PREVIEW_OWNER)
        set_property(TARGET "${target}" PROPERTY LAXIS_STUDIO_PREVIEW_JNI TRUE)
    endif()
    if(seed_SPARSE_QUEUE_AUDIT)
        target_link_options("${target}" INTERFACE
            "LINKER:--wrap=laxis_studio_owner_request_json" "LINKER:--wrap=laxis_studio_owner_start_json")
    endif()
    if(seed_SPARSE_QUEUE)
        if(NOT seed_SPARSE_QUEUE_SILENT)
            target_link_options("${target}" INTERFACE "LINKER:--wrap=laxis_studio_launch_services")
        endif()
        foreach(symbol IN ITEMS laxis_reader_bounded_queue_make_value
                laxis_reader_bounded_queue_enqueue_value laxis_reader_bounded_queue_dequeue_value)
            target_link_options("${target}" INTERFACE "LINKER:--wrap=${symbol}")
        endforeach()
    endif()
    if(seed_PRODUCTION)
        target_link_options("${target}" INTERFACE
            "LINKER:--wrap=laxis_native_startup_pair"
            "LINKER:--wrap=laxis_native_cell_new"
            "LINKER:--wrap=laxis_native_box_i64")
        set(services_profile)
        if(seed_OWNED_SERVICES)
            set(services_profile OWNED_SERVICES)
            target_link_options("${target}" INTERFACE "LINKER:--wrap=laxis_studio_launch_services")
        endif()
        target_compile_definitions("${target}" PRIVATE LAXIS_STOCK_NATIVE_TEST=1)
        laxis_add_boxed_restart_abi("${target}_boxed_restart_abi"
            ${services_profile} BOOTSTRAP "${seed_BOOTSTRAP}" WORKER_TARGET "${target}")
        target_link_libraries("${target}" PRIVATE "${target}_boxed_restart_abi")
        if(seed_JOINT_RUN)
            laxis_add_studio_joint_run_abi("${target}_joint_run"
                BOOTSTRAP "${seed_BOOTSTRAP}" STOCK_ABI "${target}_boxed_restart_abi")
            target_link_libraries("${target}" PRIVATE "${target}_joint_run")
        endif()
        if(seed_JOINT_CALL_TASK)
            set_property(TARGET "${target}" PROPERTY LAXIS_COMPILED_CLI_JOINT_RUN TRUE)
        endif()
        if(NOT seed_OWNED_SERVICES)
            target_link_libraries("${target}" PRIVATE laxis_android_native_test_session)
        endif()
        set(package_data "${CMAKE_CURRENT_BINARY_DIR}/${target}-closed-library-package.S")
        set(package_driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-standalone-aot-envelope-assembly.sh")
        file(GLOB package_compiler_inputs CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-*.lxs")
        set(package_inputs)
        foreach(unit IN ITEMS envelope owner lowering package)
            list(APPEND package_inputs
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_closed_library_${unit}.lxs")
        endforeach()
        add_custom_command(
            OUTPUT "${package_data}"
            COMMAND "${laxis_seed_bash}" "${package_driver}" --closed-library-package-data "${seed_BOOTSTRAP}" "${package_data}"
            DEPENDS "${package_driver}" "${seed_BOOTSTRAP}" ${package_inputs} ${package_compiler_inputs}
            VERBATIM)
        set(worker_data "${CMAKE_CURRENT_BINARY_DIR}/${target}-closed-library-worker.S")
        add_custom_command(
            OUTPUT "${worker_data}"
            COMMAND "${laxis_seed_bash}" "${package_driver}" --closed-library-worker-data "${seed_BOOTSTRAP}" "${worker_data}"
            DEPENDS "${package_driver}" "${seed_BOOTSTRAP}" ${package_compiler_inputs}
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_closed_library_worker.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_closed_library_activation.lxs"
            VERBATIM)
        target_sources("${target}" PRIVATE "${package_data}" "${worker_data}")
        set_property(TARGET "${target}" PROPERTY LAXIS_COMPILED_CLI_BOOTSTRAP "${seed_BOOTSTRAP}")
    endif()
    if(seed_FIRST_STAGE)
        target_link_libraries("${target}" PRIVATE laxis_android_data_activation)
    endif()
    if(seed_PRODUCTION OR seed_NATIVE_ENTRY)
        target_link_libraries("${target}" PRIVATE laxis_android_loader_frames "${target}_preferences")
        if(NOT seed_OWNED_SERVICES)
            target_link_libraries("${target}" PRIVATE laxis_android_timer_clock)
        endif()
    endif()
    target_link_libraries("${target}" PRIVATE c)
    set_target_properties("${target}" PROPERTIES LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)
endfunction()


# Attach only to the replacement library, never the historical C++ bridge.
function(laxis_link_studio_jni target seed_target)
    cmake_parse_arguments(PARSE_ARGV 2 transport "ANDROID_STARTER" "" "")
    if(transport_UNPARSED_ARGUMENTS OR transport_KEYWORDS_MISSING_VALUES)
        message(FATAL_ERROR "Unknown Studio JNI transport option")
    endif()
    if(NOT TARGET "${target}" OR NOT TARGET "${seed_target}")
        message(FATAL_ERROR "Studio JNI requires a replacement library and a linked Studio seed")
    endif()
    get_target_property(bootstrap "${seed_target}" LAXIS_COMPILED_CLI_BOOTSTRAP)
    if(NOT bootstrap AND IS_ABSOLUTE "${LAXIS_STUDIO_BOOTSTRAP}")
        set(bootstrap "${LAXIS_STUDIO_BOOTSTRAP}")
    endif()
    if(NOT IS_ABSOLUTE "${bootstrap}")
        message(FATAL_ERROR "Studio JNI requires a build-owned LAXIS compiler")
    endif()
    find_program(laxis_jni_bash bash REQUIRED)
    set(driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-standalone-aot-envelope-assembly.sh")
    set(source "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-jni-transport.lxs")
    set(jni_profile --studio-jni)
    get_target_property(preview_jni "${seed_target}" LAXIS_STUDIO_PREVIEW_JNI)
    if(preview_jni)
        set(jni_profile --studio-preview-jni)
        list(APPEND source
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-preview-jni-frame.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-preview-jni-input.lxs")
    endif()
    if(transport_ANDROID_STARTER)
        if(preview_jni)
            set(jni_profile --studio-preview-starter-jni)
        else()
            set(jni_profile --studio-starter-jni)
        endif()
        list(APPEND source "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-starter-jni.lxs")
        laxis_generate_starter_journal_companion("${target}_starter" BOOTSTRAP "${bootstrap}")
        target_link_libraries("${target}" PRIVATE "${target}_starter")
    endif()
    file(GLOB compiler_inputs CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-*.lxs")
    set(generated "${CMAKE_CURRENT_BINARY_DIR}/${target}-studio-jni.S")
    add_custom_command(
        OUTPUT "${generated}"
        COMMAND "${laxis_jni_bash}" "${driver}" "${jni_profile}" "${bootstrap}" "${generated}"
        DEPENDS "${driver}" "${bootstrap}" "${source}" ${compiler_inputs}
        VERBATIM)
    target_sources("${target}" PRIVATE "${generated}")
    set_target_properties("${target}" PROPERTIES LINKER_LANGUAGE C)
    target_link_libraries("${target}" PRIVATE "${seed_target}" c)
endfunction()

# Link Studio requests and project-task transport to the same compiled seed
# as Android. Standalone compiler, library and export commands are separate.
function(laxis_add_studio_request_cli target seed_target)
    if(NOT TARGET "${seed_target}")
        message(FATAL_ERROR "Studio CLI requests require a linked Studio seed")
    endif()
    add_executable("${target}")
    get_target_property(bootstrap "${seed_target}" LAXIS_COMPILED_CLI_BOOTSTRAP)
    if(bootstrap)
        find_program(laxis_cli_bash bash REQUIRED)
        set(driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-standalone-aot-envelope-assembly.sh")
        file(GLOB cli_compiler_inputs CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-*.lxs")
        set(source "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-compiled-cli.lxs"
                   "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-compiled-cli-output.lxs"
                   "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-compiled-cli-task.lxs"
                   "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-git-ref-descriptor.lxs"
                   "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-git-ref-model.lxs"
                   "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-git-ref-files.lxs"
                   "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-argv-cli.lxs"
                   "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-compiled-cli-library.lxs"
                   "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_closed_library_publish.lxs"
                   "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-compiled-cli-library-run.lxs")
        get_target_property(cli_joint_run "${seed_target}" LAXIS_COMPILED_CLI_JOINT_RUN)
        set(cli_profile --compiled-cli)
        if(cli_joint_run)
            set(cli_profile --compiled-cli-joint-run)
            list(APPEND source "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-compiled-cli-joint-task.lxs")
        endif()
        set(generated "${CMAKE_CURRENT_BINARY_DIR}/${target}-compiled-cli.S")
        add_custom_command(
            OUTPUT "${generated}"
            COMMAND "${laxis_cli_bash}" "${driver}" "${cli_profile}" "${bootstrap}" "${generated}"
            DEPENDS "${driver}" "${bootstrap}" "${source}" ${cli_compiler_inputs}
            VERBATIM)
        set(apk_generated "${CMAKE_CURRENT_BINARY_DIR}/${target}-studio-apk-cli.S")
        add_custom_command(
            OUTPUT "${apk_generated}"
            COMMAND "${laxis_cli_bash}" "${driver}" --studio-apk-cli "${bootstrap}" "${apk_generated}"
            DEPENDS "${driver}" "${bootstrap}" ${cli_compiler_inputs}
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-apk-cli.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-apk-loopback.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-apk-export-plan.lxs"
            VERBATIM)
        set(staged_generated "${CMAKE_CURRENT_BINARY_DIR}/${target}-studio-git-staged.S")
        set(staged_sources)
        foreach(unit IN ITEMS native_request_sha256 native_git_sha1 studio-git-ref-descriptor
                native_git_index_v2 native_git_index_owner native_git_pack_index_v2
                native_git_pack_index_owner native_git_pack_binding native_git_object_inflate
                native_git_packed_object native_git_delta native_git_packed_delta
                native_git_pack_catalogue native_git_pack_lookup native_git_loose_object
                native_git_stage_object_owner studio-git-ref-model native_git_blob_compare
                native_git_staged_head native_git_staged_tree native_git_staged_compare
                native_git_staged_abi_v2 native_git_object_format native_git_staged_reply
                studio-git-local-staged-cli)
            list(APPEND staged_sources "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/${unit}.lxs")
        endforeach()
        add_custom_command(
            OUTPUT "${staged_generated}"
            COMMAND "${laxis_cli_bash}" "${driver}" --git-staged-cli-owner "${bootstrap}" "${staged_generated}"
            DEPENDS "${driver}" "${bootstrap}" ${cli_compiler_inputs} ${staged_sources}
            VERBATIM)
        target_sources("${target}" PRIVATE "${generated}" "${apk_generated}" "${staged_generated}")
        # Android's platform inflater only; never bundle a Git or zlib binary.
        target_link_libraries("${target}" PRIVATE z)
        set_property(TARGET "${target}" PROPERTY LAXIS_STAGED_GIT_SYSTEM_ZLIB TRUE)
    else()
        # Explicit non-production compatibility verification only.
        target_sources("${target}" PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-cli.c")
    endif()
    target_link_libraries("${target}" PRIVATE "${seed_target}" c)
    target_link_options("${target}" PRIVATE -Wl,--no-undefined,-z,max-page-size=16384)
endfunction()

# Build-owned native application entry, not an APK or a dynamic workspace
# compiler. The Android launcher must supply the arena and platform ABI.
function(laxis_add_standalone_native_entry target)
    cmake_parse_arguments(PARSE_ARGV 1 app "RETAINED_SESSION" "BOOTSTRAP" "SOURCES")
    if(app_UNPARSED_ARGUMENTS OR app_KEYWORDS_MISSING_VALUES OR
            NOT IS_ABSOLUTE "${app_BOOTSTRAP}" OR NOT app_SOURCES)
        message(FATAL_ERROR "Standalone native entry requires an absolute BOOTSTRAP and explicit SOURCES")
    endif()
    foreach(source IN LISTS app_SOURCES)
        if(NOT IS_ABSOLUTE "${source}")
            message(FATAL_ERROR "Standalone app sources require absolute build-owned paths")
        endif()
    endforeach()
    find_program(laxis_app_bash bash REQUIRED)
    set(driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-closed-source-assembly.sh")
    file(GLOB compiler_inputs CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-*.lxs")
    set(generated "${CMAKE_CURRENT_BINARY_DIR}/${target}-standalone-entry.S")
    set(entry_profile --boxed-app)
    if(app_RETAINED_SESSION)
        set(entry_profile --boxed-app-session)
    endif()
    add_custom_command(
        OUTPUT "${generated}"
        COMMAND "${laxis_app_bash}" "${driver}" ${entry_profile}
            "${app_BOOTSTRAP}" "${generated}" ${app_SOURCES}
        DEPENDS "${driver}" "${app_BOOTSTRAP}" ${compiler_inputs} ${app_SOURCES}
        VERBATIM)
    # Build only the four core Graph operations for exported apps; Studio
    # already emits these from the same LAXIS source in its workspace seed.
    set(graph_driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-native-callables-assembly.sh")
    set(graph_generated "${CMAKE_CURRENT_BINARY_DIR}/${target}-standalone-graph.S")
    add_custom_command(
        OUTPUT "${graph_generated}"
        COMMAND "${laxis_app_bash}" "${graph_driver}" --standalone-graph
            "${app_BOOTSTRAP}" "${graph_generated}"
        DEPENDS "${graph_driver}" "${app_BOOTSTRAP}" ${compiler_inputs}
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../native_circular_cons.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_dictionary_pairs.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_circular_cons_calls.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_graph.lxs"
        VERBATIM)
    add_library("${target}" STATIC "${generated}" "${graph_generated}")
    target_link_libraries("${target}" PRIVATE laxis_android_native_callables)
    set_target_properties("${target}" PROPERTIES LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)
endfunction()

# Standalone Android wire contract; separate from Studio's IDE response.
function(laxis_add_standalone_native_reply target)
    cmake_parse_arguments(PARSE_ARGV 1 app "RETAINED_SESSION" "BOOTSTRAP" "")
    if(app_UNPARSED_ARGUMENTS OR app_KEYWORDS_MISSING_VALUES OR NOT IS_ABSOLUTE "${app_BOOTSTRAP}")
        message(FATAL_ERROR "Standalone native reply requires an absolute BOOTSTRAP")
    endif()
    find_program(laxis_app_bash bash REQUIRED)
    set(driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-studio-request-json-assembly.sh")
    file(GLOB compiler_inputs CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-*.lxs")
    set(generated "${CMAKE_CURRENT_BINARY_DIR}/${target}-standalone-reply.S")
    add_custom_command(
        OUTPUT "${generated}"
        COMMAND "${laxis_app_bash}" "${driver}" --standalone-app
            "${app_BOOTSTRAP}" "${generated}"
        DEPENDS "${driver}" "${app_BOOTSTRAP}" ${compiler_inputs}
            "${laxis_standalone}/studio-json-model.lxs" "${laxis_standalone}/studio-json-text.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-request-json.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/studio-json-text-view.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/standalone-app-reply.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/standalone-app-state.lxs"
        VERBATIM)
    set(launch_owner "${CMAKE_CURRENT_BINARY_DIR}/${target}-standalone-owner.S")
    set(owner_profile --standalone-launch-owner)
    set(service_sources)
    set(owner_inputs "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/standalone-app-owner.lxs")
    if(app_RETAINED_SESSION)
        set(owner_profile --standalone-owner-retained)
        foreach(input IN ITEMS owner retire registry)
            list(APPEND owner_inputs
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/standalone-app-session-${input}.lxs")
        endforeach()
        list(APPEND owner_inputs
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/standalone-app-session-arena.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/standalone-app-session-closures.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_heap_mark.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_heap_roots.lxs")
        set(services "${CMAKE_CURRENT_BINARY_DIR}/${target}-standalone-services.S")
        set(timer "${CMAKE_CURRENT_BINARY_DIR}/${target}-standalone-timer.S")
        list(APPEND service_sources "${services}" "${timer}")
        add_custom_command(
            OUTPUT "${services}"
            COMMAND "${laxis_app_bash}" "${driver}" --standalone-owner-services --retained-service-capacity
                "${app_BOOTSTRAP}" "${services}"
            DEPENDS "${driver}" "${app_BOOTSTRAP}" ${compiler_inputs}
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../native_circular_cons.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/event_registry.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_timer_event_layout.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_owned_event.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_owned_event_activation.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_disposable_services.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_circular_cons_calls.lxs"
            VERBATIM)
        set(timer_driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-native-timer-queue-assembly.sh")
        add_custom_command(
            OUTPUT "${timer}"
            COMMAND "${laxis_app_bash}" "${timer_driver}" --owned-virtual-runtime --retained-service-capacity
                "${app_BOOTSTRAP}" "${timer}"
            DEPENDS "${timer_driver}" "${app_BOOTSTRAP}" ${compiler_inputs}
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/timer_queue.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/timer_condition_literals.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_timer_event_layout.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_owned_virtual_timer.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_owned_wall_clock.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/timer_clock_policy.lxs"
                "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_interpreter_wall_clock.lxs"
            VERBATIM)
    endif()
    add_custom_command(
        OUTPUT "${launch_owner}"
        COMMAND "${laxis_app_bash}" "${driver}" ${owner_profile}
            "${app_BOOTSTRAP}" "${launch_owner}"
        DEPENDS "${driver}" "${app_BOOTSTRAP}" ${compiler_inputs}
            ${owner_inputs}
        VERBATIM)
    add_library("${target}" STATIC "${generated}" "${launch_owner}" ${service_sources}
        "${laxis_standalone}/studio-wire-buffer.S")
    target_link_libraries("${target}" PRIVATE laxis_android_native_callables laxis_android_loader_frames c)
    set_target_properties("${target}" PROPERTIES LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)
endfunction()

# Separate build-owned Android launcher. No legacy JNI symbols or source
# assets are required. The packaging caller chooses the app source inputs.
function(laxis_add_standalone_linked_app_library target)
    cmake_parse_arguments(PARSE_ARGV 1 app "RETAINED_SESSION" "BOOTSTRAP" "SOURCES")
    if(app_UNPARSED_ARGUMENTS OR app_KEYWORDS_MISSING_VALUES OR
            NOT IS_ABSOLUTE "${app_BOOTSTRAP}" OR NOT app_SOURCES)
        message(FATAL_ERROR "Linked app library requires an absolute BOOTSTRAP and explicit SOURCES")
    endif()
    if(NOT ANDROID OR NOT ANDROID_ABI STREQUAL "arm64-v8a")
        message(FATAL_ERROR "Linked app launcher requires ARM64 Android")
    endif()
    set(session_option)
    if(app_RETAINED_SESSION)
        set(session_option RETAINED_SESSION)
    endif()
    laxis_add_standalone_native_entry("${target}_entry" ${session_option}
        BOOTSTRAP "${app_BOOTSTRAP}" SOURCES ${app_SOURCES})
    laxis_add_standalone_native_reply("${target}_reply" ${session_option} BOOTSTRAP "${app_BOOTSTRAP}")
    find_program(laxis_app_bash bash REQUIRED)
    set(jni_driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-standalone-aot-envelope-assembly.sh")
    set(jni_source "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/standalone-app-jni.lxs")
    file(GLOB jni_compiler_inputs CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-*.lxs")
    set(jni_generated "${CMAKE_CURRENT_BINARY_DIR}/${target}-standalone-jni.S")
    set(jni_profile --standalone-app-jni)
    if(app_RETAINED_SESSION)
        set(jni_profile --standalone-app-session-jni)
        list(APPEND jni_source "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/standalone-app-session-jni.lxs")
    endif()
    add_custom_command(
        OUTPUT "${jni_generated}"
        COMMAND "${laxis_app_bash}" "${jni_driver}" ${jni_profile}
            "${app_BOOTSTRAP}" "${jni_generated}"
        DEPENDS "${jni_driver}" "${app_BOOTSTRAP}" ${jni_source} ${jni_compiler_inputs}
        VERBATIM)
    add_library("${target}" SHARED "${jni_generated}")
    set_target_properties("${target}" PROPERTIES LINKER_LANGUAGE C)
    target_link_libraries("${target}" PRIVATE "${target}_reply" "${target}_entry" c)
    target_link_options("${target}" PRIVATE -Wl,--no-undefined,--exclude-libs,ALL,-z,max-page-size=16384)
    if(app_RETAINED_SESSION)
        target_link_options("${target}" PRIVATE
            -Wl,--wrap=laxis_native_closure_new,--wrap=laxis_native_startup_pair
            -Wl,--wrap=laxis_native_cell_new,--wrap=laxis_native_cell_get)
        target_link_libraries("${target}" PRIVATE m)
    endif()
    set_target_properties("${target}" PROPERTIES OUTPUT_NAME laxis_app C_VISIBILITY_PRESET hidden)
endfunction()

# Explicit, build-owned verification companion. Calling this function does
# not change the normal Studio, JNI, release, or Gradle target. Link a
# separate verification executable against this library and the stock seed;
# selecting its authorized route and pinned private fd is the caller's job.
function(laxis_generate_starter_journal_companion target)
    cmake_parse_arguments(PARSE_ARGV 1 companion "" "BOOTSTRAP" "")
    if(companion_UNPARSED_ARGUMENTS OR companion_KEYWORDS_MISSING_VALUES OR
            NOT IS_ABSOLUTE "${companion_BOOTSTRAP}" OR NOT EXISTS "${companion_BOOTSTRAP}")
        message(FATAL_ERROR "Starter journal companion requires only an absolute build-owned BOOTSTRAP")
    endif()
    if(NOT ANDROID OR NOT ANDROID_ABI STREQUAL "arm64-v8a")
        message(FATAL_ERROR "Starter journal companion requires the ARM64 Android verification toolchain")
    endif()
    find_program(laxis_starter_bash bash REQUIRED)
    set(driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-native-workspace-seed-assembly.sh")
    set(generated "${CMAKE_CURRENT_BINARY_DIR}/${target}-starter.S")
    set(abi "${CMAKE_CURRENT_BINARY_DIR}/${target}-starter-abi.S")
    # Always consult committed HEAD: the provenance can change even when no
    # source timestamp did. The driver preserves unchanged output bytes.
    add_custom_target("${target}_emit"
        COMMAND "${laxis_starter_bash}" "${driver}" --starter-journal-companion
            "${companion_BOOTSTRAP}" "${generated}" "${abi}"
        BYPRODUCTS "${generated}" "${abi}"
        VERBATIM)
    add_library("${target}" STATIC "${generated}" "${abi}")
    add_dependencies("${target}" "${target}_emit")
    target_compile_definitions("${target}" PRIVATE
        LAXIS_STARTER_COMPANION_ONLY LAXIS_ENABLE_STARTER_FILESYSTEM LAXIS_ENABLE_STARTER_OWNER
        LAXIS_ENABLE_STARTER_OWNER_BRIDGE LAXIS_ENABLE_STARTER_JOURNAL_IO
        LAXIS_ENABLE_STARTER_JOURNAL_COMPOSITE LAXIS_ENABLE_STARTER_INTENT_DIGEST
        LAXIS_ENABLE_STARTER_OWNER_SERVICE)
    set_target_properties("${target}" PROPERTIES LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)
endfunction()

# Explicit boxed restart ABI companion. The supplied worker target owns
# the disposable constructor and services. Nothing links this by default.
function(laxis_add_boxed_restart_abi target)
    cmake_parse_arguments(PARSE_ARGV 1 restart "OWNED_SERVICES" "BOOTSTRAP;WORKER_TARGET" "")
    if(restart_UNPARSED_ARGUMENTS OR restart_KEYWORDS_MISSING_VALUES OR
            NOT IS_ABSOLUTE "${restart_BOOTSTRAP}" OR NOT EXISTS "${restart_BOOTSTRAP}" OR
            NOT TARGET "${restart_WORKER_TARGET}")
        message(FATAL_ERROR "Boxed restart ABI requires an absolute BOOTSTRAP and explicit worker target")
    endif()
    if(NOT ANDROID OR NOT ANDROID_ABI STREQUAL "arm64-v8a")
        message(FATAL_ERROR "Boxed restart ABI requires the ARM64 Android toolchain")
    endif()
    find_program(laxis_restart_bash bash REQUIRED)
    set(driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-standalone-aot-envelope-assembly.sh")
    set(generated "${CMAKE_CURRENT_BINARY_DIR}/${target}-abi.S")
    file(GLOB compiler_inputs CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/managed/arm64-*.lxs")
    add_custom_command(
        OUTPUT "${generated}"
        COMMAND "${laxis_restart_bash}" "${driver}" --boxed-restart-abi
            "${restart_BOOTSTRAP}" "${generated}"
        DEPENDS "${driver}" "${restart_BOOTSTRAP}" ${compiler_inputs}
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_restart_scope.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_boxed_restart_abi.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_boxed_restart_imports.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_boxed_restart_image.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_boxed_restart_activation.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/event_registry.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_timer_event_layout.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_owned_event.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_owned_event_activation.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_disposable_services.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_boxed_restart_scan.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_boxed_restart_producer.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/boxed-restart-text-words.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../integrated/boxed-restart-link-plan.lxs"
        VERBATIM)
    set(timer_driver "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../build-native-timer-queue-assembly.sh")
    set(timer_generated "${CMAKE_CURRENT_BINARY_DIR}/${target}-virtual-timer.S")
    set(timer_profile --owned-virtual-runtime)
    if(restart_OWNED_SERVICES)
        set(timer_profile --live-owned-services-abi)
    endif()
    add_custom_command(
        OUTPUT "${timer_generated}"
        COMMAND "${laxis_restart_bash}" "${timer_driver}" ${timer_profile}
            "${restart_BOOTSTRAP}" "${timer_generated}"
        DEPENDS "${timer_driver}" "${restart_BOOTSTRAP}" ${compiler_inputs}
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/timer_queue.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/timer_condition_literals.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_timer_event_layout.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_owned_virtual_timer.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_owned_wall_clock.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/timer_clock_policy.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_interpreter_wall_clock.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_studio_live_services.lxs"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_studio_test_owner.lxs"
        VERBATIM)
    add_library("${target}" STATIC "${generated}" "${timer_generated}")
    laxis_add_boxed_link_prepare("${target}_relocations" BOOTSTRAP "${restart_BOOTSTRAP}")
    target_link_libraries("${target}" PRIVATE "${restart_WORKER_TARGET}" laxis_android_native_callables "${target}_relocations")
    set_target_properties("${target}" PROPERTIES LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)
endfunction()

# Co-linkable native Run owner. It shares the verified stock primitives
# but has its own restart implementation and sealed-image import table.
function(laxis_add_studio_joint_run_abi target)
    cmake_parse_arguments(PARSE_ARGV 1 joint "" "BOOTSTRAP;STOCK_ABI" "")
    if(joint_UNPARSED_ARGUMENTS OR joint_KEYWORDS_MISSING_VALUES OR
            NOT IS_ABSOLUTE "${joint_BOOTSTRAP}" OR NOT EXISTS "${joint_BOOTSTRAP}" OR
            NOT TARGET "${joint_STOCK_ABI}")
        message(FATAL_ERROR "Studio joint Run requires an absolute BOOTSTRAP and explicit stock ABI target")
    endif()
    if(NOT ANDROID OR NOT ANDROID_ABI STREQUAL "arm64-v8a")
        message(FATAL_ERROR "Studio joint Run requires the ARM64 Android toolchain")
    endif()
    find_program(joint_bash bash REQUIRED)
    set(root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/..")
    set(owner_driver "${root}/build-studio-source-reader-assembly.sh")
    set(link_driver "${root}/build-standalone-aot-envelope-assembly.sh")
    set(owner "${CMAKE_CURRENT_BINARY_DIR}/${target}-owner.S")
    set(abi "${CMAKE_CURRENT_BINARY_DIR}/${target}-abi.S")
    set(stage "${CMAKE_CURRENT_BINARY_DIR}/${target}-stage.S")
    file(GLOB compiler_inputs CONFIGURE_DEPENDS
        "${root}/integrated/managed/arm64-*.lxs"
        "${root}/integrated/boxed-*.lxs"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_boxed_*.lxs"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_timer_*.lxs")
    list(APPEND compiler_inputs "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/event_registry.lxs"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/native_restart_scope.lxs")
    add_custom_command(
        OUTPUT "${owner}"
        COMMAND "${joint_bash}" "${owner_driver}" --boxed-candidate-joint-restart-runtime
            "${joint_BOOTSTRAP}" "${owner}"
        DEPENDS "${owner_driver}" "${joint_BOOTSTRAP}" ${compiler_inputs}
        VERBATIM)
    add_custom_command(
        OUTPUT "${abi}"
        COMMAND "${joint_bash}" "${link_driver}" --boxed-candidate-studio-runtime-abi
            "${joint_BOOTSTRAP}" "${abi}"
        DEPENDS "${link_driver}" "${joint_BOOTSTRAP}" ${compiler_inputs}
        VERBATIM)
    add_custom_command(
        OUTPUT "${stage}"
        COMMAND "${joint_bash}" "${link_driver}" --boxed-isolated-candidate-restart-stage
            "${joint_BOOTSTRAP}" "${stage}"
        DEPENDS "${link_driver}" "${joint_BOOTSTRAP}" ${compiler_inputs}
        VERBATIM)
    add_library("${target}" STATIC "${owner}" "${abi}" "${stage}")
    target_link_libraries("${target}" PRIVATE "${joint_STOCK_ABI}")
    target_link_options("${target}" INTERFACE "LINKER:--exclude-libs,lib${target}.a")
    set_target_properties("${target}" PROPERTIES LINKER_LANGUAGE C POSITION_INDEPENDENT_CODE ON)
endfunction()

# Declare the actual production graph, not historical targets or a proof APK.
# The build driver must choose real, ordered .lxs launcher sources explicitly;
# no fixture or legacy implementation is selected as a default.
function(laxis_add_android_release_targets)
    cmake_parse_arguments(PARSE_ARGV 0 release "MIXED_RETENTION;JOINT_RUN;JOINT_CALL_TASK;CONSOLE_ASSETS;WINDOW_PREVIEW_OWNER;PROJECT_NAMED_COMPILE_ONLY;PROJECT_NAMED_NATIVE_RUN;PROJECT_LINKED_BUILD;CONDITION_SELECTED_RUN;VERIFIED_DEBUG" "BOOTSTRAP;STUDIO_SOURCE" "APP_SOURCES")
    if(release_UNPARSED_ARGUMENTS OR
            NOT IS_ABSOLUTE "${release_BOOTSTRAP}" OR NOT EXISTS "${release_BOOTSTRAP}" OR
            IS_DIRECTORY "${release_BOOTSTRAP}" OR IS_SYMLINK "${release_BOOTSTRAP}")
        message(FATAL_ERROR "LAXIS Android release requires an absolute, build-owned LAXIS_STUDIO_BOOTSTRAP executable; no APK built")
    endif()
    if(NOT IS_ABSOLUTE "${release_STUDIO_SOURCE}" OR NOT EXISTS "${release_STUDIO_SOURCE}" OR
            NOT release_STUDIO_SOURCE MATCHES "[.]lxs$" OR NOT release_APP_SOURCES)
        message(FATAL_ERROR "LAXIS Android release requires explicit LAXIS_RELEASE_STANDALONE_SOURCES (.lxs, ordered entry last); no default launcher or APK")
    endif()
    set(seen)
    foreach(path IN LISTS release_APP_SOURCES)
        if(NOT IS_ABSOLUTE "${path}" OR NOT EXISTS "${path}" OR IS_DIRECTORY "${path}" OR
                IS_SYMLINK "${path}" OR NOT path MATCHES "[.]lxs$" OR path IN_LIST seen)
            message(FATAL_ERROR "Invalid or duplicate build-owned standalone LAXIS release input: ${path}")
        endif()
        list(APPEND seen "${path}")
    endforeach()
    if((release_PROJECT_NAMED_COMPILE_ONLY AND release_PROJECT_NAMED_NATIVE_RUN) OR
            (release_PROJECT_LINKED_BUILD AND (release_PROJECT_NAMED_COMPILE_ONLY OR release_PROJECT_NAMED_NATIVE_RUN)))
        message(FATAL_ERROR "Choose one Named Project release profile")
    endif()
    set(seed_profile FIRST_STAGE PRODUCTION OWNED_SERVICES)
    if(release_MIXED_RETENTION)
        list(APPEND seed_profile MIXED_RETENTION)
    endif()
    if(release_JOINT_RUN)
        list(APPEND seed_profile JOINT_RUN)
    endif()
    if(release_JOINT_CALL_TASK)
        list(APPEND seed_profile JOINT_CALL_TASK)
    endif()
    if(release_CONSOLE_ASSETS)
        if(NOT release_JOINT_RUN)
            message(FATAL_ERROR "Release Console assets require the native Studio joint Run owner")
        endif()
        list(APPEND seed_profile CONSOLE_ASSETS)
    endif()
    if(release_WINDOW_PREVIEW_OWNER)
        list(APPEND seed_profile WINDOW_PREVIEW_OWNER)
    endif()
    if(release_PROJECT_NAMED_COMPILE_ONLY)
        list(APPEND seed_profile PROJECT_NAMED_COMPILE_ONLY)
    elseif(release_PROJECT_NAMED_NATIVE_RUN)
        list(APPEND seed_profile PROJECT_NAMED_NATIVE_RUN)
    elseif(release_PROJECT_LINKED_BUILD)
        list(APPEND seed_profile PROJECT_LINKED_BUILD)
    endif()
    if(release_CONDITION_SELECTED_RUN)
        list(APPEND seed_profile CONDITION_SELECTED_RUN)
    endif()
    if(release_VERIFIED_DEBUG)
        list(APPEND seed_profile VERIFIED_DEBUG)
    endif()
    laxis_generate_workspace_seed(laxis_studio_seed ${seed_profile}
        BOOTSTRAP "${release_BOOTSTRAP}" STUDIO_SOURCE "${release_STUDIO_SOURCE}")
    add_library(lisp_studio SHARED)
    target_link_options(lisp_studio PRIVATE -Wl,--no-undefined,-z,max-page-size=16384)
    laxis_add_studio_request_cli(lisp laxis_studio_seed)
    # Android launches this executable under the existing installed ABI name.
    set_target_properties(lisp PROPERTIES OUTPUT_NAME libnativelisp_cli.so)
    laxis_add_standalone_linked_app_library(laxis_app
        BOOTSTRAP "${release_BOOTSTRAP}" SOURCES ${release_APP_SOURCES})
endfunction()

# Configuration-time migration gate. Check the reachable target closure so a
# static archive cannot hide a retained C/C++ translation unit in the APK.
# Android SDK system libraries are outside the project logic. A custom linked
# target or unresolved generator expression must not bypass inspection.
function(laxis_assert_android_release_assembly_graph)
    set(pending ${ARGN})
    set(seen)
    set(blockers)
    while(pending)
        list(POP_FRONT pending target)
        if(target IN_LIST seen)
            continue()
        endif()
        list(APPEND seen "${target}")
        if(NOT TARGET "${target}")
            list(APPEND blockers "Unverified release target: ${target}")
            continue()
        endif()
        get_target_property(imported "${target}" IMPORTED)
        if(imported)
            list(APPEND blockers "Unverified imported project target: ${target}")
            continue()
        endif()
        get_target_property(sources "${target}" SOURCES)
        if(sources)
            get_target_property(verified_debug_assembly "${target}" LAXIS_VERIFIED_DEBUG_ASSEMBLY)
            foreach(source IN LISTS sources)
                get_source_file_property(language "${source}" LANGUAGE)
                if(source IN_LIST verified_debug_assembly)
                    get_source_file_property(generated "${source}" GENERATED)
                    if(NOT generated OR NOT language STREQUAL "ASM" OR NOT source MATCHES "[.]lxd$" OR source MATCHES "[$]<")
                        list(APPEND blockers "${target}: ${source} is not generated Debug assembly")
                    endif()
                elseif(NOT source MATCHES "[.][sS]$" OR source MATCHES "[$]<")
                    list(APPEND blockers "${target}: ${source}")
                elseif(language AND NOT language STREQUAL "ASM")
                    list(APPEND blockers "${target}: ${source} forced to compile as ${language}")
                endif()
            endforeach()
        endif()
        foreach(property IN ITEMS LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
            get_target_property(edges "${target}" "${property}")
            if(edges)
                foreach(edge IN LISTS edges)
                    if(edge MATCHES "^[$]<LINK_ONLY:([A-Za-z0-9_+-]+)>$")
                        set(edge "${CMAKE_MATCH_1}")
                    endif()
                    if(TARGET "${edge}")
                        list(APPEND pending "${edge}")
                    elseif(edge STREQUAL "z" AND ANDROID AND target STREQUAL "lisp")
                        get_target_property(staged_zlib "${target}" LAXIS_STAGED_GIT_SYSTEM_ZLIB)
                        if(NOT staged_zlib)
                            list(APPEND blockers "${target}: unverified link dependency ${edge}")
                        endif()
                    elseif(NOT edge MATCHES "^(c|m|dl|log|android|atomic)$")
                        list(APPEND blockers "${target}: unverified link dependency ${edge}")
                    endif()
                endforeach()
            endif()
        endforeach()
    endwhile()
    if(blockers)
        list(REMOVE_DUPLICATES blockers)
        list(SORT blockers)
        list(JOIN blockers "\n  " summary)
        message(FATAL_ERROR "LAXIS Android release blocked before build; the active graph contains project C/C++ or unverified inputs. No APK built.\n  ${summary}")
    endif()
endfunction()
