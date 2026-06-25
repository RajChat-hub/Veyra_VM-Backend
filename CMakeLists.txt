cmake_minimum_required(VERSION 3.20)

# ============================================================================
# Veyra(TM) Root Build System
#
# Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
# ============================================================================

project(
    Veyra
    VERSION 0.1.0
    DESCRIPTION "Veyra Programming Language Toolchain"
    LANGUAGES C CXX
)

# ----------------------------------------------------------------------------
# Global build settings
# ----------------------------------------------------------------------------

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

include(GNUInstallDirs)

# ----------------------------------------------------------------------------
# Options
# ----------------------------------------------------------------------------

option(VEYRA_BUILD_SHARED_LIBS "Build shared libraries where applicable" OFF)
option(VEYRA_BUILD_TOOLS "Build Veyra command-line tools" ON)
option(VEYRA_BUILD_VM "Build Veyra VM" ON)
option(VEYRA_BUILD_RUNTIME "Build Veyra runtime" ON)
option(VEYRA_BUILD_STDLIB "Build Veyra stdlib" ON)
option(VEYRA_BUILD_TESTS "Build tests and unittests" ON)
option(VEYRA_BUILD_BENCHMARKS "Build benchmarks if sources exist" ON)
option(VEYRA_WARNINGS_AS_ERRORS "Treat warnings as errors" OFF)
option(VEYRA_ENABLE_INSTALL "Enable install rules" ON)

# ----------------------------------------------------------------------------
# Paths
# ----------------------------------------------------------------------------

set(VEYRA_ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
set(VEYRA_INCLUDE_DIR "${VEYRA_ROOT_DIR}/include")
set(VEYRA_LIB_DIR "${VEYRA_ROOT_DIR}/lib")
set(VEYRA_RUNTIME_DIR "${VEYRA_ROOT_DIR}/runtime")
set(VEYRA_VM_DIR "${VEYRA_ROOT_DIR}/vm")
set(VEYRA_TOOLS_DIR "${VEYRA_ROOT_DIR}/tools")
set(VEYRA_STDLIB_DIR "${VEYRA_ROOT_DIR}/stdlib")
set(VEYRA_TEST_DIR "${VEYRA_ROOT_DIR}/test")
set(VEYRA_UNITTEST_DIR "${VEYRA_ROOT_DIR}/unittests")
set(VEYRA_VALIDATION_TEST_DIR "${VEYRA_ROOT_DIR}/validation-test")
set(VEYRA_BENCHMARK_DIR "${VEYRA_ROOT_DIR}/benchmark")
set(VEYRA_THIRD_PARTY_DIR "${VEYRA_ROOT_DIR}/third_party")
set(VEYRA_RUNTIME_INCLUDE_DIR "${VEYRA_RUNTIME_DIR}/include")
set(VEYRA_VM_INCLUDE_DIR "${VEYRA_VM_DIR}/include")

set(VEYRA_OUTPUT_BIN_DIR "${CMAKE_BINARY_DIR}/bin")
set(VEYRA_OUTPUT_LIB_DIR "${CMAKE_BINARY_DIR}/lib")
set(VEYRA_OUTPUT_ARCHIVE_DIR "${CMAKE_BINARY_DIR}/lib")

# ----------------------------------------------------------------------------
# Modules / helper includes
# ----------------------------------------------------------------------------

list(APPEND CMAKE_MODULE_PATH
    "${VEYRA_ROOT_DIR}/cmake"
    "${VEYRA_ROOT_DIR}/cmake/modules"
)

foreach(_cmake_helper
    "${VEYRA_ROOT_DIR}/cmake/VeyraBuildTypes.cmake"
    "${VEYRA_ROOT_DIR}/cmake/VeyraCompilerOptions.cmake"
    "${VEYRA_ROOT_DIR}/cmake/VeyraVMConfig.cmake"
    "${VEYRA_ROOT_DIR}/cmake/VeyraRuntimeConfig.cmake"
    "${VEYRA_ROOT_DIR}/cmake/VeyraInstall.cmake"
    "${VEYRA_ROOT_DIR}/cmake/modules/VeyraDetectPlatform.cmake"
)
    if(EXISTS "${_cmake_helper}")
        include("${_cmake_helper}")
    endif()
endforeach()

# ----------------------------------------------------------------------------
# Build metadata
# ----------------------------------------------------------------------------

if(EXISTS "${VEYRA_ROOT_DIR}/VERSION")
    file(READ "${VEYRA_ROOT_DIR}/VERSION" VEYRA_VERSION_FILE_CONTENT)
    string(STRIP "${VEYRA_VERSION_FILE_CONTENT}" VEYRA_VERSION_FILE_CONTENT)
else()
    set(VEYRA_VERSION_FILE_CONTENT "${PROJECT_VERSION}")
endif()

message(STATUS "Configuring Veyra ${VEYRA_VERSION_FILE_CONTENT}")
message(STATUS "Source directory: ${VEYRA_ROOT_DIR}")
message(STATUS "Build directory: ${CMAKE_BINARY_DIR}")

# ----------------------------------------------------------------------------
# Source discovery helpers
# ----------------------------------------------------------------------------

function(veyra_collect_sources out_var)
    set(_all_files "")

    foreach(_dir IN LISTS ARGN)
        if(EXISTS "${_dir}")
            file(GLOB_RECURSE _dir_files CONFIGURE_DEPENDS
                "${_dir}/*.c"
                "${_dir}/*.cc"
                "${_dir}/*.cpp"
                "${_dir}/*.cxx"
            )
            list(APPEND _all_files ${_dir_files})
        endif()
    endforeach()

    list(REMOVE_DUPLICATES _all_files)
    set(${out_var} "${_all_files}" PARENT_SCOPE)
endfunction()

function(veyra_collect_headers out_var)
    set(_all_files "")

    foreach(_dir IN LISTS ARGN)
        if(EXISTS "${_dir}")
            file(GLOB_RECURSE _dir_files CONFIGURE_DEPENDS
                "${_dir}/*.h"
                "${_dir}/*.hh"
                "${_dir}/*.hpp"
                "${_dir}/*.hxx"
                "${_dir}/*.def"
                "${_dir}/*.inc"
            )
            list(APPEND _all_files ${_dir_files})
        endif()
    endforeach()

    list(REMOVE_DUPLICATES _all_files)
    set(${out_var} "${_all_files}" PARENT_SCOPE)
endfunction()

function(veyra_collect_text_assets out_var)
    set(_all_files "")

    foreach(_dir IN LISTS ARGN)
        if(EXISTS "${_dir}")
            file(GLOB_RECURSE _dir_files CONFIGURE_DEPENDS
                "${_dir}/*.vey"
                "${_dir}/*.json"
                "${_dir}/*.md"
                "${_dir}/*.txt"
            )
            list(APPEND _all_files ${_dir_files})
        endif()
    endforeach()

    list(REMOVE_DUPLICATES _all_files)
    set(${out_var} "${_all_files}" PARENT_SCOPE)
endfunction()

function(veyra_source_group_tree base_dir)
    foreach(_file IN LISTS ARGN)
        if(EXISTS "${_file}")
            file(RELATIVE_PATH _rel "${base_dir}" "${_file}")
            get_filename_component(_group "${_rel}" DIRECTORY)
            if(_group STREQUAL "")
                set(_group "\\")
            endif()
            string(REPLACE "/" "\\" _group "${_group}")
            source_group("${_group}" FILES "${_file}")
        endif()
    endforeach()
endfunction()

function(veyra_apply_common_target_settings target_name)
    target_include_directories(${target_name}
        PUBLIC
            "${VEYRA_INCLUDE_DIR}"
            "${VEYRA_RUNTIME_INCLUDE_DIR}"
            "${VEYRA_VM_INCLUDE_DIR}"
    )

    target_compile_definitions(${target_name}
        PUBLIC
            VEYRA_VERSION_STRING="${VEYRA_VERSION_FILE_CONTENT}"
    )

    if(MSVC)
        target_compile_options(${target_name}
            PRIVATE
                /W4
                /permissive-
                /EHsc
                /Zc:__cplusplus
        )
        if(VEYRA_WARNINGS_AS_ERRORS)
            target_compile_options(${target_name} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target_name}
            PRIVATE
                -Wall
                -Wextra
                -Wpedantic
        )
        if(VEYRA_WARNINGS_AS_ERRORS)
            target_compile_options(${target_name} PRIVATE -Werror)
        endif()
    endif()

    set_target_properties(${target_name}
        PROPERTIES
            ARCHIVE_OUTPUT_DIRECTORY "${VEYRA_OUTPUT_ARCHIVE_DIR}"
            LIBRARY_OUTPUT_DIRECTORY "${VEYRA_OUTPUT_LIB_DIR}"
            RUNTIME_OUTPUT_DIRECTORY "${VEYRA_OUTPUT_BIN_DIR}"
            FOLDER "Veyra"
    )
endfunction()

# ----------------------------------------------------------------------------
# Global source collection
# ----------------------------------------------------------------------------

veyra_collect_sources(VEYRA_LIB_SOURCES "${VEYRA_LIB_DIR}")
veyra_collect_sources(VEYRA_RUNTIME_SOURCES "${VEYRA_RUNTIME_DIR}")
veyra_collect_sources(VEYRA_VM_SOURCES "${VEYRA_VM_DIR}")
veyra_collect_sources(VEYRA_TOOL_SOURCES "${VEYRA_TOOLS_DIR}")

veyra_collect_headers(VEYRA_PUBLIC_HEADERS
    "${VEYRA_INCLUDE_DIR}"
    "${VEYRA_RUNTIME_INCLUDE_DIR}"
    "${VEYRA_VM_INCLUDE_DIR}"
)

veyra_collect_text_assets(VEYRA_STDLIB_ASSETS "${VEYRA_STDLIB_DIR}")

# ----------------------------------------------------------------------------
# Core library
# ----------------------------------------------------------------------------

if(VEYRA_LIB_SOURCES)
    add_library(veyra-core ${VEYRA_LIB_SOURCES} ${VEYRA_PUBLIC_HEADERS})
    add_library(Veyra::Core ALIAS veyra-core)

    veyra_apply_common_target_settings(veyra-core)

    target_include_directories(veyra-core
        PUBLIC
            "${VEYRA_INCLUDE_DIR}"
    )

    set_target_properties(veyra-core
        PROPERTIES
            OUTPUT_NAME "veyra-core"
            FOLDER "Libraries"
    )

    veyra_source_group_tree("${VEYRA_ROOT_DIR}" ${VEYRA_LIB_SOURCES} ${VEYRA_PUBLIC_HEADERS})
endif()

# ----------------------------------------------------------------------------
# Runtime library
# ----------------------------------------------------------------------------

if(VEYRA_BUILD_RUNTIME AND VEYRA_RUNTIME_SOURCES)
    add_library(veyra-runtime ${VEYRA_RUNTIME_SOURCES})
    add_library(Veyra::Runtime ALIAS veyra-runtime)

    veyra_apply_common_target_settings(veyra-runtime)

    target_include_directories(veyra-runtime
        PUBLIC
            "${VEYRA_RUNTIME_INCLUDE_DIR}"
            "${VEYRA_INCLUDE_DIR}"
    )

    if(TARGET veyra-core)
        target_link_libraries(veyra-runtime PUBLIC veyra-core)
    endif()

    set_target_properties(veyra-runtime
        PROPERTIES
            OUTPUT_NAME "veyra-runtime"
            FOLDER "Runtime"
    )

    veyra_source_group_tree("${VEYRA_ROOT_DIR}" ${VEYRA_RUNTIME_SOURCES})
endif()

# ----------------------------------------------------------------------------
# VM library
# ----------------------------------------------------------------------------

if(VEYRA_BUILD_VM AND VEYRA_VM_SOURCES)
    set(VEYRA_VM_LIBRARY_SOURCES "")
    set(VEYRA_VM_TOOL_ENTRY_SOURCES "")

    foreach(_vm_src IN LISTS VEYRA_VM_SOURCES)
        string(FIND "${_vm_src}" "/vm/tools/" _is_vm_tool)
        if(_is_vm_tool EQUAL -1)
            list(APPEND VEYRA_VM_LIBRARY_SOURCES "${_vm_src}")
        else()
            list(APPEND VEYRA_VM_TOOL_ENTRY_SOURCES "${_vm_src}")
        endif()
    endforeach()

    if(VEYRA_VM_LIBRARY_SOURCES)
        add_library(veyravm ${VEYRA_VM_LIBRARY_SOURCES})
        add_library(Veyra::VM ALIAS veyravm)

        veyra_apply_common_target_settings(veyravm)

        target_include_directories(veyravm
            PUBLIC
                "${VEYRA_VM_INCLUDE_DIR}"
                "${VEYRA_INCLUDE_DIR}"
                "${VEYRA_RUNTIME_INCLUDE_DIR}"
        )

        if(TARGET veyra-core)
            target_link_libraries(veyravm PUBLIC veyra-core)
        endif()

        if(TARGET veyra-runtime)
            target_link_libraries(veyravm PUBLIC veyra-runtime)
        endif()

        set_target_properties(veyravm
            PROPERTIES
                OUTPUT_NAME "veyravm"
                FOLDER "VM"
        )

        veyra_source_group_tree("${VEYRA_ROOT_DIR}" ${VEYRA_VM_LIBRARY_SOURCES})
    endif()
endif()

# ----------------------------------------------------------------------------
# Tool executable helper
# ----------------------------------------------------------------------------

function(veyra_add_tool tool_name tool_source)
    if(NOT EXISTS "${tool_source}")
        return()
    endif()

    add_executable(${tool_name} "${tool_source}")
    veyra_apply_common_target_settings(${tool_name})

    if(TARGET veyra-core)
        target_link_libraries(${tool_name} PRIVATE veyra-core)
    endif()

    if(TARGET veyra-runtime)
        target_link_libraries(${tool_name} PRIVATE veyra-runtime)
    endif()

    if(TARGET veyravm)
        target_link_libraries(${tool_name} PRIVATE veyravm)
    endif()

    set_target_properties(${tool_name}
        PROPERTIES
            FOLDER "Tools"
    )

    veyra_source_group_tree("${VEYRA_ROOT_DIR}" "${tool_source}")
endfunction()

# ----------------------------------------------------------------------------
# Project tools
# ----------------------------------------------------------------------------

if(VEYRA_BUILD_TOOLS)
    veyra_add_tool(veyra         "${VEYRA_TOOLS_DIR}/veyra/main.cpp")
    veyra_add_tool(veyrc         "${VEYRA_TOOLS_DIR}/veyrc/main.cpp")
    veyra_add_tool(veyra-format  "${VEYRA_TOOLS_DIR}/veyra-format/main.cpp")
    veyra_add_tool(veyra-doc     "${VEYRA_TOOLS_DIR}/veyra-doc/main.cpp")
    veyra_add_tool(veyra-lsp     "${VEYRA_TOOLS_DIR}/veyra-lsp/main.cpp")
    veyra_add_tool(veyra-objdump "${VEYRA_TOOLS_DIR}/veyra-objdump/main.cpp")
    veyra_add_tool(veyra-verify  "${VEYRA_TOOLS_DIR}/veyra-verify/main.cpp")
    veyra_add_tool(veyra-pack    "${VEYRA_TOOLS_DIR}/veyra-pack/main.cpp")
    veyra_add_tool(veyra-run     "${VEYRA_TOOLS_DIR}/veyra-run/main.cpp")

    if(EXISTS "${VEYRA_VM_DIR}/tools/veyravm/main.cpp")
        add_executable(veyravm-tool "${VEYRA_VM_DIR}/tools/veyravm/main.cpp")
        veyra_apply_common_target_settings(veyravm-tool)

        if(TARGET veyravm)
            target_link_libraries(veyravm-tool PRIVATE veyravm)
        endif()

        if(TARGET veyra-runtime)
            target_link_libraries(veyravm-tool PRIVATE veyra-runtime)
        endif()

        if(TARGET veyra-core)
            target_link_libraries(veyravm-tool PRIVATE veyra-core)
        endif()

        set_target_properties(veyravm-tool
            PROPERTIES
                OUTPUT_NAME "veyravm"
                FOLDER "Tools"
        )

        veyra_source_group_tree("${VEYRA_ROOT_DIR}" "${VEYRA_VM_DIR}/tools/veyravm/main.cpp")
    endif()
endif()

# ----------------------------------------------------------------------------
# Stdlib build
# ----------------------------------------------------------------------------

if(VEYRA_BUILD_STDLIB AND EXISTS "${VEYRA_STDLIB_DIR}/build/CMakeLists.txt")
    add_subdirectory("${VEYRA_STDLIB_DIR}/build")
endif()

# ----------------------------------------------------------------------------
# Tests
# ----------------------------------------------------------------------------

if(VEYRA_BUILD_TESTS)
    enable_testing()

    veyra_collect_sources(VEYRA_TEST_SOURCES "${VEYRA_TEST_DIR}")
    veyra_collect_sources(VEYRA_UNITTEST_SOURCES "${VEYRA_UNITTEST_DIR}")
    veyra_collect_sources(VEYRA_VALIDATION_TEST_SOURCES "${VEYRA_VALIDATION_TEST_DIR}")

    if(VEYRA_TEST_SOURCES)
        add_executable(veyra-tests ${VEYRA_TEST_SOURCES})
        veyra_apply_common_target_settings(veyra-tests)

        if(TARGET veyra-core)
            target_link_libraries(veyra-tests PRIVATE veyra-core)
        endif()
        if(TARGET veyra-runtime)
            target_link_libraries(veyra-tests PRIVATE veyra-runtime)
        endif()
        if(TARGET veyravm)
            target_link_libraries(veyra-tests PRIVATE veyravm)
        endif()

        set_target_properties(veyra-tests PROPERTIES FOLDER "Tests")
        add_test(NAME veyra-tests COMMAND veyra-tests)
        veyra_source_group_tree("${VEYRA_ROOT_DIR}" ${VEYRA_TEST_SOURCES})
    endif()

    if(VEYRA_UNITTEST_SOURCES)
        add_executable(veyra-unittests ${VEYRA_UNITTEST_SOURCES})
        veyra_apply_common_target_settings(veyra-unittests)

        if(TARGET veyra-core)
            target_link_libraries(veyra-unittests PRIVATE veyra-core)
        endif()
        if(TARGET veyra-runtime)
            target_link_libraries(veyra-unittests PRIVATE veyra-runtime)
        endif()
        if(TARGET veyravm)
            target_link_libraries(veyra-unittests PRIVATE veyravm)
        endif()

        set_target_properties(veyra-unittests PROPERTIES FOLDER "Tests")
        add_test(NAME veyra-unittests COMMAND veyra-unittests)
        veyra_source_group_tree("${VEYRA_ROOT_DIR}" ${VEYRA_UNITTEST_SOURCES})
    endif()

    if(VEYRA_VALIDATION_TEST_SOURCES)
        add_executable(veyra-validation-tests ${VEYRA_VALIDATION_TEST_SOURCES})
        veyra_apply_common_target_settings(veyra-validation-tests)

        if(TARGET veyra-core)
            target_link_libraries(veyra-validation-tests PRIVATE veyra-core)
        endif()
        if(TARGET veyra-runtime)
            target_link_libraries(veyra-validation-tests PRIVATE veyra-runtime)
        endif()
        if(TARGET veyravm)
            target_link_libraries(veyra-validation-tests PRIVATE veyravm)
        endif()

        set_target_properties(veyra-validation-tests PROPERTIES FOLDER "Tests")
        add_test(NAME veyra-validation-tests COMMAND veyra-validation-tests)
        veyra_source_group_tree("${VEYRA_ROOT_DIR}" ${VEYRA_VALIDATION_TEST_SOURCES})
    endif()
endif()

# ----------------------------------------------------------------------------
# Benchmarks
# ----------------------------------------------------------------------------

if(VEYRA_BUILD_BENCHMARKS)
    veyra_collect_sources(VEYRA_BENCHMARK_SOURCES "${VEYRA_BENCHMARK_DIR}")

    if(VEYRA_BENCHMARK_SOURCES)
        add_executable(veyra-benchmarks ${VEYRA_BENCHMARK_SOURCES})
        veyra_apply_common_target_settings(veyra-benchmarks)

        if(TARGET veyra-core)
            target_link_libraries(veyra-benchmarks PRIVATE veyra-core)
        endif()
        if(TARGET veyra-runtime)
            target_link_libraries(veyra-benchmarks PRIVATE veyra-runtime)
        endif()
        if(TARGET veyravm)
            target_link_libraries(veyra-benchmarks PRIVATE veyravm)
        endif()

        set_target_properties(veyra-benchmarks PROPERTIES FOLDER "Benchmarks")
        veyra_source_group_tree("${VEYRA_ROOT_DIR}" ${VEYRA_BENCHMARK_SOURCES})
    endif()
endif()

# ----------------------------------------------------------------------------
# Convenience umbrella targets
# ----------------------------------------------------------------------------

add_custom_target(veyra-all-tools)
set_target_properties(veyra-all-tools PROPERTIES FOLDER "Meta")

foreach(_tool_target
    veyra
    veyrc
    veyra-format
    veyra-doc
    veyra-lsp
    veyra-objdump
    veyra-verify
    veyra-pack
    veyra-run
    veyravm-tool
)
    if(TARGET ${_tool_target})
        add_dependencies(veyra-all-tools ${_tool_target})
    endif()
endforeach()

add_custom_target(veyra-libraries)
set_target_properties(veyra-libraries PROPERTIES FOLDER "Meta")

foreach(_lib_target
    veyra-core
    veyra-runtime
    veyravm
)
    if(TARGET ${_lib_target})
        add_dependencies(veyra-libraries ${_lib_target})
    endif()
endforeach()

# ----------------------------------------------------------------------------
# Install
# ----------------------------------------------------------------------------

if(VEYRA_ENABLE_INSTALL)
    foreach(_install_target
        veyra-core
        veyra-runtime
        veyravm
        veyra
        veyrc
        veyra-format
        veyra-doc
        veyra-lsp
        veyra-objdump
        veyra-verify
        veyra-pack
        veyra-run
        veyravm-tool
        veyra-tests
        veyra-unittests
        veyra-validation-tests
        veyra-benchmarks
    )
        if(TARGET ${_install_target})
            install(
                TARGETS ${_install_target}
                RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
                LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
                ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
            )
        endif()
    endforeach()

    if(EXISTS "${VEYRA_INCLUDE_DIR}")
        install(
            DIRECTORY "${VEYRA_INCLUDE_DIR}/"
            DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
        )
    endif()

    if(EXISTS "${VEYRA_RUNTIME_INCLUDE_DIR}")
        install(
            DIRECTORY "${VEYRA_RUNTIME_INCLUDE_DIR}/"
            DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
        )
    endif()

    if(EXISTS "${VEYRA_VM_INCLUDE_DIR}")
        install(
            DIRECTORY "${VEYRA_VM_INCLUDE_DIR}/"
            DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
        )
    endif()

    if(EXISTS "${VEYRA_STDLIB_DIR}")
        install(
            DIRECTORY "${VEYRA_STDLIB_DIR}/"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/veyra/stdlib-src"
        )
    endif()

    foreach(_root_doc
        README.md
        LICENSE
        COPYING
        CHANGELOG.md
        ROADMAP.md
        SECURITY.md
        VERSION
    )
        if(EXISTS "${VEYRA_ROOT_DIR}/${_root_doc}")
            install(
                FILES "${VEYRA_ROOT_DIR}/${_root_doc}"
                DESTINATION "${CMAKE_INSTALL_DATADIR}/veyra"
            )
        endif()
    endforeach()
endif()

# ----------------------------------------------------------------------------
# Summary
# ----------------------------------------------------------------------------

list(LENGTH VEYRA_LIB_SOURCES VEYRA_LIB_SOURCES_COUNT)
list(LENGTH VEYRA_RUNTIME_SOURCES VEYRA_RUNTIME_SOURCES_COUNT)
list(LENGTH VEYRA_VM_SOURCES VEYRA_VM_SOURCES_COUNT)
list(LENGTH VEYRA_TOOL_SOURCES VEYRA_TOOL_SOURCES_COUNT)
list(LENGTH VEYRA_PUBLIC_HEADERS VEYRA_PUBLIC_HEADERS_COUNT)
list(LENGTH VEYRA_STDLIB_ASSETS VEYRA_STDLIB_ASSETS_COUNT)

message(STATUS "---------------- Veyra Build Summary ----------------")
message(STATUS "Core sources      : ${VEYRA_LIB_SOURCES_COUNT}")
message(STATUS "Runtime sources   : ${VEYRA_RUNTIME_SOURCES_COUNT}")
message(STATUS "VM sources        : ${VEYRA_VM_SOURCES_COUNT}")
message(STATUS "Tool sources      : ${VEYRA_TOOL_SOURCES_COUNT}")
message(STATUS "Public headers    : ${VEYRA_PUBLIC_HEADERS_COUNT}")
message(STATUS "Stdlib assets     : ${VEYRA_STDLIB_ASSETS_COUNT}")
message(STATUS "Build tools       : ${VEYRA_BUILD_TOOLS}")
message(STATUS "Build VM          : ${VEYRA_BUILD_VM}")
message(STATUS "Build runtime     : ${VEYRA_BUILD_RUNTIME}")
message(STATUS "Build stdlib      : ${VEYRA_BUILD_STDLIB}")
message(STATUS "Build tests       : ${VEYRA_BUILD_TESTS}")
message(STATUS "Build benchmarks  : ${VEYRA_BUILD_BENCHMARKS}")
message(STATUS "Install enabled   : ${VEYRA_ENABLE_INSTALL}")
message(STATUS "-----------------------------------------------------")