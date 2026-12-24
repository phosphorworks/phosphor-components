# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later
#
# phosphor_add_text_weight_test(<name> [STYLED_CONTROLS] <directory>...)
#
# Adds the test <name>. It fails when a text in a QML file below one of the
# directories sets no weight of the type scale, or no font family. The rule and
# the exceptions are in check_text_weight.cpp. STYLED_CONTROLS leaves out the
# controls of Qt Quick Controls, for a program that sets the style
# Phosphor.Style.
#
# A repository that uses Phosphor.Design includes this file from the source
# tree of phosphor-components, so that all of them have one check.

set(_phosphor_text_weight_source "${CMAKE_CURRENT_LIST_DIR}/check_text_weight.cpp")

function(phosphor_add_text_weight_test name)
    cmake_parse_arguments(PARSE_ARGV 1 _arg "STYLED_CONTROLS" "" "")
    set(_options)
    if(_arg_STYLED_CONTROLS)
        set(_options --styled-controls)
    endif()
    find_package(Qt6 REQUIRED COMPONENTS Core)
    add_executable(${name} "${_phosphor_text_weight_source}")
    target_compile_features(${name} PRIVATE cxx_std_23)
    target_compile_definitions(${name} PRIVATE QT_NO_CAST_FROM_ASCII)
    target_link_libraries(${name} PRIVATE Qt6::Core)
    add_test(NAME ${name} COMMAND ${name} ${_options} ${_arg_UNPARSED_ARGUMENTS})
    # The check itself: a text that it must find, and one that it must not.
    add_test(NAME ${name}_selftest COMMAND ${name} --selftest)
    # The test isolation of phosphor-libs, where the tree has it.
    if(COMMAND phosphor_apply_test_isolation)
        phosphor_apply_test_isolation(${name})
        phosphor_apply_test_isolation(${name} ${name}_selftest)
    endif()
endfunction()
