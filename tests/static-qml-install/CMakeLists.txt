# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later
#
# Checks that an installed phosphor-components tree exports PhosphorDesign,
# PhosphorStyle and PhosphorSettings as usable STATIC QML CMake packages. Skips
# when install dirs are absolute (such as in Nix builds, where DESTDIR cannot
# relocate them).
# It also configures a project that builds phosphor-design from source with an
# installed phosphor-libs, and that finds PhosphorIpc in another directory.

foreach(_pc_dir IN ITEMS CMAKE_INSTALL_LIBDIR CMAKE_INSTALL_INCLUDEDIR KDE_INSTALL_LIBDIR KDE_INSTALL_INCLUDEDIR)
    if(IS_ABSOLUTE "${${_pc_dir}}")
        message(STATUS "phosphor_components_static_qml_install: not built, ${_pc_dir} is absolute")
        return()
    endif()
endforeach()

# The packages that the installed ones find (PhosphorIpc of phosphor-libs)
# come from where this build found them. A ";" would split the argument.
string(REPLACE ";" "|" _pc_dependency_prefix_path "${CMAKE_PREFIX_PATH}")

add_test(NAME phosphor_components_static_qml_install
    COMMAND ${CMAKE_COMMAND}
        "-DPHOSPHOR_BUILD_DIR=${CMAKE_BINARY_DIR}"
        "-DPHOSPHOR_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}"
        "-DPHOSPHOR_INSTALL_LIBDIR=${KDE_INSTALL_LIBDIR}"
        "-DPHOSPHOR_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/work"
        "-DPHOSPHOR_CONSUMER_DIR=${CMAKE_CURRENT_SOURCE_DIR}/consumer"
        "-DPHOSPHOR_SUBPROJECT_DIR=${CMAKE_CURRENT_SOURCE_DIR}/subproject"
        "-DPHOSPHOR_GENERATOR=${CMAKE_GENERATOR}"
        "-DPHOSPHOR_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
        "-DPHOSPHOR_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
        "-DPHOSPHOR_CXX_FLAGS=${CMAKE_CXX_FLAGS}"
        "-DPHOSPHOR_BUILD_TYPE=${CMAKE_BUILD_TYPE}"
        "-DPHOSPHOR_DEPENDENCY_PREFIX_PATH=${_pc_dependency_prefix_path}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/RunInstallTest.cmake"
)
set_tests_properties(phosphor_components_static_qml_install PROPERTIES
    TIMEOUT 600
    LABELS install
)
