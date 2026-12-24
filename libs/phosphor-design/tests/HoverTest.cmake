# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later
#
# phosphor_add_hover_test(<name> <directory>...)
#
# Adds the test <name>. It fails when a control of QtQuick.Templates or of
# QtQuick.Controls.Basic, or an AbstractButton of QtQuick.Controls, in a QML file below
# one of the directories does not show the pointer. The rule and the exceptions are in check_hover.cpp.
#
# A repository that uses Phosphor.Design includes this file from the source
# tree of phosphor-components, so that all of them have one check.

set(_phosphor_hover_source "${CMAKE_CURRENT_LIST_DIR}/check_hover.cpp")

function(phosphor_add_hover_test name)
    find_package(Qt6 REQUIRED COMPONENTS Core)
    add_executable(${name} "${_phosphor_hover_source}")
    target_compile_features(${name} PRIVATE cxx_std_23)
    target_compile_definitions(${name} PRIVATE QT_NO_CAST_FROM_ASCII)
    target_link_libraries(${name} PRIVATE Qt6::Core)
    add_test(NAME ${name} COMMAND ${name} ${ARGN})
    # The check itself: a control that it must find, and one that it must not.
    add_test(NAME ${name}_selftest COMMAND ${name} --selftest)
    # The test isolation of phosphor-libs, where the tree has it.
    if(COMMAND phosphor_apply_test_isolation)
        phosphor_apply_test_isolation(${name})
        phosphor_apply_test_isolation(${name} ${name}_selftest)
    endif()
endfunction()
