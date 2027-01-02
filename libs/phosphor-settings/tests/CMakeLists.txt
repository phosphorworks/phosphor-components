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
    Qt6::QuickTest
)
string(JOIN "|" _phosphor_settings_qml_joined ${_phosphor_settings_qml})
target_compile_definitions(test_settings_load PRIVATE
    PHOSPHOR_SETTINGS_QML_FILES="${_phosphor_settings_qml_joined}"
    PHOSPHOR_SETTINGS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/.."
)
foreach(_style IN ITEMS Fusion Basic)
    string(TOLOWER "${_style}" _style_lower)
    set(_style_test "test_settings_load_${_style_lower}")
    add_test(NAME ${_style_test} COMMAND test_settings_load)
    phosphor_apply_test_isolation(test_settings_load ${_style_test})
    set_property(TEST ${_style_test} APPEND PROPERTY LABELS "phosphorcomponents")
    phosphor_append_test_environment(${_style_test}
        "QT_QPA_PLATFORM=offscreen"
        "QT_QUICK_CONTROLS_STYLE=${_style}"
    )
endforeach()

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

phosphorcomponents_add_test(test_curve_dialog
    PhosphorSettingsQml
    PhosphorSettingsQmlplugin
    PhosphorDesignQmlplugin
    PhosphorStyleQmlplugin
    PhosphorControlQmlplugin
    PhosphorControl::PhosphorControl
    Qt6::QuickControls2
    Qt6::QuickTest
)
target_include_directories(test_curve_dialog PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../phosphor-design/tests
)
# Curves computes what PhosphorAnimation plays, and the test compares the two.
# A configure of this library on its own has no PhosphorAnimation.
if(NOT TARGET PhosphorAnimation::PhosphorAnimation)
    find_package(PhosphorAnimation CONFIG QUIET)
endif()
if(TARGET PhosphorAnimation::PhosphorAnimation)
    target_link_libraries(test_curve_dialog PRIVATE PhosphorAnimation::PhosphorAnimation)
    target_compile_definitions(test_curve_dialog PRIVATE PHOSPHOR_SETTINGS_WITH_ANIMATION)
endif()

phosphorcomponents_add_test(test_value_parts
    PhosphorSettingsQml
    PhosphorSettingsQmlplugin
    PhosphorDesignQmlplugin
    PhosphorStyleQmlplugin
    PhosphorControlQmlplugin
    PhosphorControl::PhosphorControl
    Qt6::QuickControls2
    Qt6::QuickTest
)
target_include_directories(test_value_parts PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../phosphor-design/tests
)

if(TARGET phosphor_settings_translations AND TARGET Qt6::lupdate)
    phosphorcomponents_add_catalog_test(test_settings_catalogs
        CATALOG phosphor-settings
        TARGET phosphor_settings_translations
        SOURCES ${_phosphor_settings_qml} ${_phosphor_settings_js}
    )
endif()
