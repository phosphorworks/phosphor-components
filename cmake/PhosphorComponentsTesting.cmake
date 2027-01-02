# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later
#
# phosphorcomponents_add_test(<name> [<library>...])
#
# Adds the test <name> from <name>.cpp in the current directory. It links Qt
# Core, Quick and Test, PhosphorPaths and the libraries given, runs on the
# offscreen platform and has the label "phosphorcomponents".
#
# phosphorcomponents_add_catalog_test(<name> CATALOG <catalog> TARGET <target> SOURCES <file>...)
#
# Adds the test <name>, which checks the catalogs translations/<catalog>_<lang>.ts
# of the library whose tests/ directory calls it. <target> compiles the catalogs,
# and <file>... are the QML and JavaScript files that hold the texts.
#
# A test of phosphorcomponents_add_test() also compiles
# PhosphorComponentsTestQmlRuntime.cpp. Before main(),
# it applies the QML runtime fixes that an app applies in its main()
# (PhosphorPaths::applyQmlRuntimeFixes()). Qt 6.8 to 6.12.1 can destroy the
# JavaScript wrapper of a live object during an incremental collection of the
# QML engine (QTBUG-152364). A test then reads a member of a live object as
# undefined ("Cannot find member data") and fails in some runs only. Below Qt
# 6.12.2 the fixes turn the incremental collection off. From Qt 6.12.2 they do
# nothing.

# No include guard: the Qt targets that find_package makes belong to the
# directory that includes this file.
find_package(Qt6 REQUIRED COMPONENTS Test Quick QuickTest Network)

# In a build against an installed phosphor-libs, or a library configured on its
# own, no other part of the tree finds PhosphorPaths.
if(NOT TARGET PhosphorPaths::PhosphorPaths)
    find_package(PhosphorPaths REQUIRED)
endif()
set(_phosphorcomponents_test_qml_runtime_source "${CMAKE_CURRENT_LIST_DIR}/PhosphorComponentsTestQmlRuntime.cpp")
set(_phosphorcomponents_catalog_test_source "${CMAKE_CURRENT_LIST_DIR}/PhosphorComponentsCatalogTest.cpp")

# Shared test isolation: a private D-Bus session and a per-target XDG sandbox.
# The module lives in phosphor-libs, whose top-level CMakeLists names its cmake/
# directory PHOSPHOR_LIBS_CMAKE_DIR. The guard covers a configure of one
# library on its own, where nothing has set it.
if(PHOSPHOR_LIBS_CMAKE_DIR AND EXISTS "${PHOSPHOR_LIBS_CMAKE_DIR}/PhosphorTestIsolation.cmake")
    include(${PHOSPHOR_LIBS_CMAKE_DIR}/PhosphorTestIsolation.cmake)
else()
    # Stand-ins so the call sites below need no guard of their own.
    # phosphor_append_test_environment is reproduced EXACTLY, because callers
    # use it for QT_QPA_PLATFORM=offscreen, which the tests need to pass at all.
    # The stand-in of the isolation gives each test an appearance socket where
    # nothing listens, as the module does: a test that loads Theme never
    # follows the desktop shell of the machine.
    function(phosphor_apply_test_isolation _target)
        cmake_parse_arguments(_pati "" "" "SOCKET_VARIABLES" ${ARGN})
        set(_test_name "${_target}")
        if(_pati_UNPARSED_ARGUMENTS)
            list(GET _pati_UNPARSED_ARGUMENTS 0 _test_name)
        endif()
        set_property(TEST ${_test_name} APPEND PROPERTY ENVIRONMENT
            "PHOSPHOR_APPEARANCE_SOCKET=${CMAKE_CURRENT_BINARY_DIR}/${_test_name}-appearance.sock")
    endfunction()
    function(phosphor_append_test_environment _test_name)
        set_property(TEST ${_test_name} APPEND PROPERTY ENVIRONMENT ${ARGN})
    endfunction()
endif()

function(phosphorcomponents_add_test name)
    add_executable(${name} ${name}.cpp "${_phosphorcomponents_test_qml_runtime_source}")
    target_link_libraries(${name}
        PRIVATE
            Qt6::Core
            Qt6::Quick
            Qt6::Test
            PhosphorPaths::PhosphorPaths
            ${ARGN}
    )
    add_test(NAME ${name} COMMAND ${name})
    phosphor_apply_test_isolation(${name})
    set_property(TEST ${name} APPEND PROPERTY LABELS "phosphorcomponents")
    phosphor_append_test_environment(${name} "QT_QPA_PLATFORM=offscreen")
endfunction()

function(phosphorcomponents_add_catalog_test name)
    cmake_parse_arguments(_catalog "" "CATALOG;TARGET" "SOURCES" ${ARGN})
    cmake_path(GET CMAKE_CURRENT_SOURCE_DIR PARENT_PATH _library_dir)
    cmake_path(GET CMAKE_CURRENT_BINARY_DIR PARENT_PATH _library_binary_dir)

    # lupdate reads the names from a file, so that the command stays short.
    set(_sources ${_catalog_SOURCES})
    list(TRANSFORM _sources PREPEND "${_library_dir}/")
    list(JOIN _sources "\n" _sources)
    set(_source_list "${CMAKE_CURRENT_BINARY_DIR}/${name}-sources.txt")
    file(GENERATE OUTPUT "${_source_list}" CONTENT "${_sources}\n")

    add_executable(${name} "${_phosphorcomponents_catalog_test_source}")
    target_link_libraries(${name} PRIVATE Qt6::Core Qt6::Test)
    target_compile_definitions(${name} PRIVATE
        PHOSPHOR_CATALOG_NAME="${_catalog_CATALOG}"
        PHOSPHOR_CATALOG_TS_DIR="${_library_dir}/translations"
        PHOSPHOR_CATALOG_QM_DIR="${_library_binary_dir}"
        PHOSPHOR_CATALOG_SOURCES="${_source_list}"
        PHOSPHOR_CATALOG_LUPDATE="$<TARGET_FILE:Qt6::lupdate>"
    )
    add_dependencies(${name} ${_catalog_TARGET})
    add_test(NAME ${name} COMMAND ${name})
    phosphor_apply_test_isolation(${name})
    set_property(TEST ${name} APPEND PROPERTY LABELS "phosphorcomponents")
endfunction()
