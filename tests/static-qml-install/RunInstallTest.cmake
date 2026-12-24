# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later
#
# cmake -P script for phosphor_components_static_qml_install.

function(run_step name)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE output)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "${name} failed (${result}):\n${output}")
    endif()
    message(STATUS "${name}: done")
    set(step_output "${output}" PARENT_SCOPE)
endfunction()

set(destdir "${PHOSPHOR_WORK_DIR}/destdir")
set(prefix "${destdir}${PHOSPHOR_INSTALL_PREFIX}")
set(consumer_build "${PHOSPHOR_WORK_DIR}/consumer-build")
file(REMOVE_RECURSE "${PHOSPHOR_WORK_DIR}")

set(ENV{DESTDIR} "${destdir}")
run_step("install" ${CMAKE_COMMAND} --install "${PHOSPHOR_BUILD_DIR}")
unset(ENV{DESTDIR})

# The licenses of the bundled fonts install with them, each with its copyright line.
foreach(_font IN ITEMS Manrope JetBrainsMono)
    file(GLOB_RECURSE _notice "${prefix}/*/LICENSE.${_font}")
    if(NOT _notice)
        message(FATAL_ERROR "the install has no LICENSE.${_font}")
    endif()
    file(READ "${_notice}" _text)
    if(NOT _text MATCHES "^Copyright .*SIL Open Font License, Version 1\\.1")
        message(FATAL_ERROR "${_notice} is not the license of the font")
    endif()
endforeach()

# The installed tree first, then where the build found its dependencies. The
# dependencies go in the environment, which CMake searches after the cache
# variable: a list in an argument of run_step would split into arguments. The
# build can have found a dependency through the environment variable itself
# (a Nix shell sets it), so its value stays, after the paths of the build.
string(REPLACE "|" ":" dependency_prefix_path "${PHOSPHOR_DEPENDENCY_PREFIX_PATH}")
if(DEFINED ENV{CMAKE_PREFIX_PATH} AND NOT "$ENV{CMAKE_PREFIX_PATH}" STREQUAL "")
    if(dependency_prefix_path STREQUAL "")
        set(dependency_prefix_path "$ENV{CMAKE_PREFIX_PATH}")
    else()
        string(APPEND dependency_prefix_path ":$ENV{CMAKE_PREFIX_PATH}")
    endif()
endif()
set(ENV{CMAKE_PREFIX_PATH} "${dependency_prefix_path}")

# Configure alone: the fault that this finds is a target that a directory
# cannot see.
run_step("configure a project with phosphor-design as a subproject" ${CMAKE_COMMAND}
    -S "${PHOSPHOR_SUBPROJECT_DIR}" -B "${PHOSPHOR_WORK_DIR}/subproject-build"
    -G "${PHOSPHOR_GENERATOR}"
    "-DCMAKE_MAKE_PROGRAM=${PHOSPHOR_MAKE_PROGRAM}"
    "-DCMAKE_CXX_COMPILER=${PHOSPHOR_CXX_COMPILER}"
    "-DCMAKE_BUILD_TYPE=${PHOSPHOR_BUILD_TYPE}"
    "-DCMAKE_PREFIX_PATH=${prefix}"
    -DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF)

run_step("configure the consumer" ${CMAKE_COMMAND}
    -S "${PHOSPHOR_CONSUMER_DIR}" -B "${consumer_build}"
    -G "${PHOSPHOR_GENERATOR}"
    "-DCMAKE_MAKE_PROGRAM=${PHOSPHOR_MAKE_PROGRAM}"
    "-DCMAKE_CXX_COMPILER=${PHOSPHOR_CXX_COMPILER}"
    "-DCMAKE_CXX_FLAGS=${PHOSPHOR_CXX_FLAGS}"
    "-DCMAKE_BUILD_TYPE=${PHOSPHOR_BUILD_TYPE}"
    "-DCMAKE_PREFIX_PATH=${prefix}"
    "-DPHOSPHOR_EXPECTED_PREFIX=${prefix}"
    -DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF)
if(step_output MATCHES "link target it defines[ \n]*\\(Phosphor[A-Za-z]*Qmlplugin\\)")
    message(FATAL_ERROR "configure the consumer warned:\n${step_output}")
endif()
run_step("build the consumer" ${CMAKE_COMMAND} --build "${consumer_build}")

set(ENV{QT_QPA_PLATFORM} "offscreen")
set(ENV{LD_LIBRARY_PATH} "${prefix}/${PHOSPHOR_INSTALL_LIBDIR}")
set(ENV{DBUS_SESSION_BUS_ADDRESS} "unix:path=${PHOSPHOR_WORK_DIR}/no-bus")
# The consumer loads Theme, which follows the desktop shell: no shell here.
set(ENV{PHOSPHOR_APPEARANCE_SOCKET} "${PHOSPHOR_WORK_DIR}/no-appearance.sock")
unset(ENV{QML_IMPORT_PATH})
unset(ENV{QML2_IMPORT_PATH})
foreach(program IN ITEMS static_qml_direct_link static_qml_import_scan)
    run_step("run ${program}" "${consumer_build}/${program}")
    message(STATUS "${step_output}")
endforeach()

file(REMOVE_RECURSE "${PHOSPHOR_WORK_DIR}")
