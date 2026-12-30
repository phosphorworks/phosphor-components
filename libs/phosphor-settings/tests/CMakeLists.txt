# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later

include(${CMAKE_CURRENT_LIST_DIR}/../../../cmake/PhosphorComponentsTesting.cmake)

phosphorcomponents_add_test(test_settings_load
    PhosphorSettingsQml
    PhosphorSettingsQmlplugin
    PhosphorDesignQmlplugin
    PhosphorStyleQmlplugin
    PhosphorControlQmlplugin
    PhosphorControl::PhosphorControl
    Qt6::QuickControls2
)
string(JOIN "|" _phosphor_settings_qml_joined ${_phosphor_settings_qml})
target_compile_definitions(test_settings_load PRIVATE
    PHOSPHOR_SETTINGS_QML_FILES="${_phosphor_settings_qml_joined}"
    PHOSPHOR_SETTINGS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/.."
)

phosphorcomponents_add_test(test_settings_shell_window
    PhosphorSettingsQml
    PhosphorSettingsQmlplugin
    PhosphorDesignQmlplugin
    PhosphorStyleQmlplugin
    PhosphorControlQmlplugin
    PhosphorControl::PhosphorControl
    Qt6::QuickControls2
    Qt6::QuickTest
)
target_include_directories(test_settings_shell_window PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../phosphor-design/tests
)
