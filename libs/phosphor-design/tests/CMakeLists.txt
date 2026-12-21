# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later

# phosphorcomponents_add_test and the test isolation.
include(${CMAKE_CURRENT_LIST_DIR}/../../../cmake/PhosphorComponentsTesting.cmake)

# Every type of Phosphor.Design loads and instantiates in a plain engine with
# the static module linked in, and gives no QML warning.
phosphorcomponents_add_test(test_design_load PhosphorDesignQml PhosphorDesignQmlplugin)
string(JOIN "|" _phosphor_design_qml_joined ${_phosphor_design_qml})
target_compile_definitions(test_design_load PRIVATE
    PHOSPHOR_DESIGN_QML_FILES="${_phosphor_design_qml_joined}")

# What a component does, in a window on the offscreen platform: QmlScene.h
# loads the scene, presses the pointer and the keys, and fails on a QML
# warning.
foreach(_test test_bar_chip test_dialog_card test_file_picker test_task_row test_path_list test_tabs test_path_bar test_palette test_layout_card test_shortcut_field test_swatch_picker test_theme test_window_state)
    phosphorcomponents_add_test(${_test} PhosphorDesignQml PhosphorDesignQmlplugin Qt6::QuickTest)
endforeach()

# The real matugen palettes that test_theme checks the roles with.
target_compile_definitions(test_theme PRIVATE PHOSPHOR_DESIGN_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data")
