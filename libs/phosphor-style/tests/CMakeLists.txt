# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later

# phosphorcomponents_add_test and the test isolation.
include(${CMAKE_CURRENT_LIST_DIR}/../../../cmake/PhosphorComponentsTesting.cmake)

# Every control of Phosphor.Style loads and instantiates in a plain engine with
# the static modules linked in, and gives no QML warning.
phosphorcomponents_add_test(test_style_load
    PhosphorStyleQml PhosphorStyleQmlplugin PhosphorDesignQmlplugin)
string(JOIN "|" _phosphor_style_qml_joined ${_phosphor_style_qml})
target_compile_definitions(test_style_load PRIVATE
    PHOSPHOR_STYLE_QML_FILES="${_phosphor_style_qml_joined}")

# What a control does, in a window on the offscreen platform. The scene helper
# is the one of the Phosphor.Design tests.
foreach(_test test_menu_item test_text_field test_style_plain_text test_progress_bar test_slider_group
    test_unit_gap test_control_icon test_switch test_slider_grip test_mark_edge test_tab_bar
    test_control_states test_accessible_steps test_held_buttons)
    phosphorcomponents_add_test(${_test}
        PhosphorStyleQml PhosphorStyleQmlplugin PhosphorDesignQmlplugin Qt6::QuickTest)
    target_include_directories(${_test} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../phosphor-design/tests)
endforeach()
