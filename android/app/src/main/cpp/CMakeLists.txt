cmake_minimum_required(VERSION 3.22)
project(laxis_studio LANGUAGES C ASM)

if(NOT ANDROID OR NOT ANDROID_ABI STREQUAL "arm64-v8a")
    message(FATAL_ERROR "LAXIS Studio's active native build requires ARM64 Android")
endif()

# This Android entry point must not enter the repository's historical
# lisp_core build. Java's existing library names are kept at the ABI
# boundary, but only the LAXIS runtime can provide these targets.
get_filename_component(laxis_root "${CMAKE_CURRENT_LIST_DIR}/../../../../.." ABSOLUTE)
set(laxis_runtime "${laxis_root}/compiler/laxis/android-runtime")
option(LAXIS_VERIFY_STUDIO_JNI "Build the linked Studio JNI library without release targets" OFF)
# Normal Studio and CLI own disposable Mixed Run teardown. Keep the
# deliberately smaller JNI-only diagnostic graph on its original route.
if(LAXIS_VERIFY_STUDIO_JNI)
    set(laxis_mixed_retention_default OFF)
else()
    set(laxis_mixed_retention_default ON)
endif()
option(LAXIS_ENABLE_MIXED_WORKER_RETENTION
    "Use the disposable Mixed Run worker cleanup owner in the release core" ${laxis_mixed_retention_default})
if(LAXIS_ENABLE_MIXED_WORKER_RETENTION AND LAXIS_VERIFY_STUDIO_JNI)
    message(FATAL_ERROR "Mixed worker retention is a release-core profile, not a JNI-only verification profile")
endif()

if(LAXIS_VERIFY_STUDIO_JNI OR NOT LAXIS_ENABLE_MIXED_WORKER_RETENTION)
    set(laxis_joint_run_default OFF)
else()
    set(laxis_joint_run_default ON)
endif()
option(LAXIS_ENABLE_STUDIO_JOINT_RUN "Connect the expanded native Studio Run owner" ${laxis_joint_run_default})
if(LAXIS_ENABLE_STUDIO_JOINT_RUN AND (LAXIS_VERIFY_STUDIO_JNI OR NOT LAXIS_ENABLE_MIXED_WORKER_RETENTION))
    message(FATAL_ERROR "Studio joint Run requires the normal Mixed-retention release core")
endif()

option(LAXIS_ENABLE_STUDIO_JOINT_CALL_TASK "Connect closed native call-task to the joint Studio owner" ${LAXIS_ENABLE_STUDIO_JOINT_RUN})
if(LAXIS_ENABLE_STUDIO_JOINT_CALL_TASK AND NOT LAXIS_ENABLE_STUDIO_JOINT_RUN)
    message(FATAL_ERROR "Joint call-task requires the native Studio joint Run owner")
endif()

# Opt-in native verification only. The Gradle release gate remains separate.
option(LAXIS_ENABLE_STUDIO_VERIFIED_DEBUG
    "Link the retained verified Debug owner and its private compiler companions" OFF)
if(LAXIS_ENABLE_STUDIO_VERIFIED_DEBUG AND LAXIS_VERIFY_STUDIO_JNI)
    message(FATAL_ERROR "Verified Debug requires the retained joint/tasks Studio build, not JNI-only verification")
endif()

# Keep the scoped image provider opt-in until the combined release lane is qualified.
option(LAXIS_ENABLE_STUDIO_CONSOLE_ASSETS "Allow project-owned PNG/PPM reads and PPM writes in the linked Console" OFF)
if(LAXIS_ENABLE_STUDIO_CONSOLE_ASSETS AND (LAXIS_VERIFY_STUDIO_JNI OR NOT LAXIS_ENABLE_STUDIO_JOINT_RUN))
    message(FATAL_ERROR "Studio Console assets require the normal native joint Run release core")
endif()

# Build-owned verification profile. It does not activate a linked Project,
# and the default Studio package continues to use the normal joint owner.
option(LAXIS_ENABLE_STUDIO_NAMED_PROJECT_COMPILE_ONLY "Verify a bounded named Project using its native compiler" OFF)
option(LAXIS_ENABLE_STUDIO_NAMED_PROJECT_NATIVE_RUN "Run a bounded named Project using its native compiler" OFF)
option(LAXIS_ENABLE_STUDIO_PROJECT_LINKED_BUILD "Offer separate native Linked Build for saved projects" OFF)
if(LAXIS_ENABLE_STUDIO_NAMED_PROJECT_COMPILE_ONLY AND LAXIS_ENABLE_STUDIO_NAMED_PROJECT_NATIVE_RUN)
    message(FATAL_ERROR "Choose one Named Project profile")
endif()
if((LAXIS_ENABLE_STUDIO_NAMED_PROJECT_COMPILE_ONLY OR LAXIS_ENABLE_STUDIO_NAMED_PROJECT_NATIVE_RUN) AND
        (LAXIS_VERIFY_STUDIO_JNI OR NOT LAXIS_ENABLE_STUDIO_JOINT_RUN
            OR LAXIS_ENABLE_STUDIO_JOINT_CALL_TASK OR LAXIS_ENABLE_STUDIO_CONSOLE_ASSETS))
    message(FATAL_ERROR "Named Project profiles require joint Run without joint call-task or Console assets")
endif()

if(LAXIS_ENABLE_STUDIO_PROJECT_LINKED_BUILD AND (LAXIS_VERIFY_STUDIO_JNI
        OR NOT LAXIS_ENABLE_STUDIO_JOINT_RUN OR LAXIS_ENABLE_STUDIO_JOINT_CALL_TASK
        OR LAXIS_ENABLE_STUDIO_CONSOLE_ASSETS OR LAXIS_ENABLE_STUDIO_NAMED_PROJECT_COMPILE_ONLY
        OR LAXIS_ENABLE_STUDIO_NAMED_PROJECT_NATIVE_RUN))
    message(FATAL_ERROR "Linked Build requires a separate regular joint Run profile without other Project profiles")
endif()

set(laxis_conditions_default OFF)
if(LAXIS_ENABLE_STUDIO_JOINT_RUN AND NOT (LAXIS_ENABLE_STUDIO_CONSOLE_ASSETS
        OR LAXIS_ENABLE_STUDIO_NAMED_PROJECT_COMPILE_ONLY OR LAXIS_ENABLE_STUDIO_NAMED_PROJECT_NATIVE_RUN
        OR LAXIS_ENABLE_STUDIO_PROJECT_LINKED_BUILD))
    set(laxis_conditions_default ON)
endif()
option(LAXIS_ENABLE_STUDIO_CONDITION_SELECTED_RUN "Run bounded native Conditions in the retained Editor" ${laxis_conditions_default})
if(LAXIS_ENABLE_STUDIO_CONDITION_SELECTED_RUN AND NOT laxis_conditions_default)
    message(FATAL_ERROR "Selected Conditions requires the normal retained joint Run profile")
endif()

set(LAXIS_RELEASE_STANDALONE_SOURCES "" CACHE STRING "Ordered absolute build-owned .lxs release launcher sources (entry last)")
include("${laxis_runtime}/components.cmake")
if(LAXIS_VERIFY_STUDIO_JNI)
    # This configuration deliberately does not define the lisp executable
    # required by Gradle packaging or a placeholder standalone launcher.
    if(NOT IS_ABSOLUTE "${LAXIS_STUDIO_BOOTSTRAP}" OR NOT EXISTS "${LAXIS_STUDIO_BOOTSTRAP}")
        message(FATAL_ERROR "Studio JNI verification needs LAXIS_STUDIO_BOOTSTRAP set to an absolute, build-owned compiler path")
    endif()
    laxis_generate_workspace_seed(laxis_studio_seed FIRST_STAGE PRODUCTION OWNED_SERVICES
        BOOTSTRAP "${LAXIS_STUDIO_BOOTSTRAP}"
        STUDIO_SOURCE "${laxis_root}/android/app/src/main/assets/studio.lxs")
    add_library(lisp_studio SHARED)
    target_link_options(lisp_studio PRIVATE -Wl,--no-undefined,-z,max-page-size=16384)
else()
    set(laxis_release_profile "")
    if(LAXIS_ENABLE_MIXED_WORKER_RETENTION)
        list(APPEND laxis_release_profile MIXED_RETENTION)
    endif()
    if(LAXIS_ENABLE_STUDIO_JOINT_RUN)
        list(APPEND laxis_release_profile JOINT_RUN)
    endif()
    if(LAXIS_ENABLE_STUDIO_JOINT_CALL_TASK)
        list(APPEND laxis_release_profile JOINT_CALL_TASK)
    endif()
    if(LAXIS_ENABLE_STUDIO_CONSOLE_ASSETS)
        list(APPEND laxis_release_profile CONSOLE_ASSETS)
    elseif(LAXIS_ENABLE_STUDIO_JOINT_CALL_TASK)
        # Standard retained Studio release: ship the LAXIS Preview worker,
        # its matching session owner and JNI transport as one profile.
        list(APPEND laxis_release_profile WINDOW_PREVIEW_OWNER)
    endif()
    if(LAXIS_ENABLE_STUDIO_NAMED_PROJECT_COMPILE_ONLY)
        list(APPEND laxis_release_profile PROJECT_NAMED_COMPILE_ONLY)
    elseif(LAXIS_ENABLE_STUDIO_NAMED_PROJECT_NATIVE_RUN)
        list(APPEND laxis_release_profile PROJECT_NAMED_NATIVE_RUN)
    elseif(LAXIS_ENABLE_STUDIO_PROJECT_LINKED_BUILD)
        list(APPEND laxis_release_profile PROJECT_LINKED_BUILD)
    endif()
    if(LAXIS_ENABLE_STUDIO_CONDITION_SELECTED_RUN)
        list(APPEND laxis_release_profile CONDITION_SELECTED_RUN)
    endif()
    if(LAXIS_ENABLE_STUDIO_VERIFIED_DEBUG)
        list(APPEND laxis_release_profile VERIFIED_DEBUG)
    endif()
    laxis_add_android_release_targets(${laxis_release_profile}
        BOOTSTRAP "${LAXIS_STUDIO_BOOTSTRAP}"
        STUDIO_SOURCE "${laxis_root}/android/app/src/main/assets/studio.lxs"
        APP_SOURCES ${LAXIS_RELEASE_STANDALONE_SOURCES})
endif()
# Only the compiled Studio seed and runtime can provide these JNI methods.
# Keep the new transport opt-in until the Android menu and release checks
# select the verified starter owner as one complete profile.
option(LAXIS_ENABLE_STUDIO_ANDROID_STARTER "Link the native LAXIS Android starter transport" OFF)
if(LAXIS_ENABLE_STUDIO_ANDROID_STARTER)
    laxis_link_studio_jni(lisp_studio laxis_studio_seed ANDROID_STARTER)
else()
    laxis_link_studio_jni(lisp_studio laxis_studio_seed)
endif()
if(LAXIS_ENABLE_STUDIO_JOINT_RUN)
    find_program(laxis_postlink_bash bash REQUIRED)
    if(NOT IS_ABSOLUTE "${CMAKE_READELF}" OR NOT EXISTS "${CMAKE_READELF}")
        message(FATAL_ERROR "Studio joint Run requires the SDK readelf for its private linker ABI gate")
    endif()
    foreach(target IN ITEMS lisp_studio lisp)
        add_custom_command(TARGET "${target}" POST_BUILD
            COMMAND "${laxis_postlink_bash}" "${laxis_root}/scripts/build-graphics-apk.sh"
                --verify-gradle-joint-elf "${CMAKE_READELF}" "$<TARGET_FILE:${target}>"
            VERBATIM)
    endforeach()
endif()

# Editor scanner is compiled LAXIS. Only the small AAPCS/JNI adapters are
# handwritten. Checking in deterministic assembly keeps builds bootstrappable
# without running an offline compiler on a phone.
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


# Verification remains deliberately separate and may report known gaps;
# the installable Android configuration never compiles through them.
if(NOT LAXIS_VERIFY_STUDIO_JNI)
    laxis_assert_android_release_assembly_graph(lisp_studio lisp laxis_app laxis_editor laxis_studio_seed)
endif()
