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
foreach(_test
    test_accessible_names
    test_app_art
    test_area_editor
    test_artwork
    test_bar_chip
    test_big_slider
    test_color_button
    test_config_files_list
    test_context_menu
    test_dialog_card
    test_expand_row
    test_file_conflict
    test_file_picker
    test_held_keys
    test_input_field
    test_layout_card
    test_list_popup
    test_nav_list
    test_notification_card
    test_palette
    test_path_bar
    test_path_list
    test_plain_text
    test_release_notes
    test_screen_bar
    test_screen_map
    test_reorder_list
    test_scrim
    test_segmented
    test_setting_columns_row
    test_setting_row
    test_setting_section
    test_shortcut_field
    test_shortcut_table
    test_status_mark
    test_swatch_picker
    test_tabs
    test_task_row
    test_text_menu
    test_text_scale
    test_theme
    test_trigger_list
    test_user_settings
    test_window_state
    test_shell_body
    test_workspace_strip
)
    phosphorcomponents_add_test(${_test} PhosphorDesignQml PhosphorDesignQmlplugin Qt6::QuickTest)
endforeach()

# test_held_keys reads the QML files of the four modules.
target_compile_definitions(test_held_keys PRIVATE PHOSPHOR_LIBS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../..")

# The words of each catalog that test_release_notes measures. Without the Qt Linguist tools it skips them.
if(TARGET phosphor_design_translations)
    cmake_path(GET CMAKE_CURRENT_BINARY_DIR PARENT_PATH _phosphor_design_qm_dir)
    target_compile_definitions(test_release_notes PRIVATE PHOSPHOR_DESIGN_QM_DIR="${_phosphor_design_qm_dir}")
    add_dependencies(test_release_notes phosphor_design_translations)
endif()

# The real matugen palettes that test_theme checks the roles with.
target_compile_definitions(test_theme PRIVATE PHOSPHOR_DESIGN_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data")

# The bundled fonts, the font of the user and the weight of strong text. The
# fonts of tests/data/fonts/make_fonts.py have the weights that the test needs.
phosphorcomponents_add_test(test_fonts PhosphorDesignQml PhosphorDesignQmlplugin Qt6::QuickTest)
target_compile_definitions(test_fonts PRIVATE PHOSPHOR_DESIGN_TEST_FONTS="${CMAKE_CURRENT_SOURCE_DIR}/data/fonts")

# The same fonts where a program does not link the module: from the installed
# plugin, and from the QML files of the source tree.
if(TARGET PhosphorDesignQmlSharedplugin)
    phosphorcomponents_add_test(test_fonts_plugin Qt6::QuickTest)
    add_dependencies(test_fonts_plugin PhosphorDesignQmlSharedplugin)
    target_compile_definitions(test_fonts_plugin PRIVATE PHOSPHOR_DESIGN_IMPORT_DIR="${CMAKE_BINARY_DIR}/qml_install")
    # A plugin that links the shared library, as the plugin of a program does.
    add_library(phosphor_design_test_fonts_plugin MODULE FontsTestPlugin.cpp)
    target_link_libraries(phosphor_design_test_fonts_plugin PRIVATE PhosphorDesignQmlShared Qt6::Gui)
    phosphorcomponents_add_test(test_fonts_shared Qt6::QuickTest)
    add_dependencies(test_fonts_shared phosphor_design_test_fonts_plugin PhosphorDesignQmlSharedplugin)
    target_compile_definitions(test_fonts_shared PRIVATE
        PHOSPHOR_DESIGN_TEST_PLUGIN="$<TARGET_FILE:phosphor_design_test_fonts_plugin>"
        PHOSPHOR_DESIGN_IMPORT_DIR="${CMAKE_BINARY_DIR}/qml_install")
endif()
phosphorcomponents_add_test(test_fonts_source Qt6::QuickTest)
phosphor_design_add_fonts(test_fonts_source SOURCES)
target_compile_definitions(test_fonts_source PRIVATE PHOSPHOR_DESIGN_IMPORT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../qml")

# DesktopAppearance against a stand-in for the desktop shell: a phosphor-ipc
# router on a private socket. The header of the type is private to the module.
phosphorcomponents_add_test(test_desktop_appearance PhosphorDesignQml PhosphorIpc::PhosphorIpc)
target_include_directories(test_desktop_appearance PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src)

# A reader that outlives the application: no source is made after its end.
phosphorcomponents_add_test(test_desktop_appearance_late PhosphorDesignQml PhosphorIpc::PhosphorIpc)
target_include_directories(test_desktop_appearance_late PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src)

# A program that exits while the application lives: the exit stops the thread
# of the source.
phosphorcomponents_add_test(test_desktop_appearance_exit PhosphorDesignQml PhosphorIpc::PhosphorIpc)
target_include_directories(test_desktop_appearance_exit PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src)

# Theme follows the appearance of the desktop shell, with the same stand-in
# and the real matugen palettes of test_theme.
phosphorcomponents_add_test(test_theme_desktop PhosphorDesignQml PhosphorDesignQmlplugin Qt6::QuickTest
    PhosphorIpc::PhosphorIpc)
target_compile_definitions(test_theme_desktop PRIVATE PHOSPHOR_DESIGN_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data")
target_include_directories(test_theme_desktop PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src)

# Theme from the source files with only Qt, as the storybook loads it. The
# test links no module, so the C++ type of Phosphor.Design is not there.
phosphorcomponents_add_test(test_theme_source Qt6::QuickTest Qt6::Network)
target_compile_definitions(test_theme_source PRIVATE
    PHOSPHOR_DESIGN_QML_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../qml")

# Each text of the four modules has weight 500 or 600.
include(${CMAKE_CURRENT_SOURCE_DIR}/TextWeightTest.cmake)
phosphor_add_text_weight_test(test_text_weight
    ${CMAKE_CURRENT_SOURCE_DIR}/../qml
    ${CMAKE_CURRENT_SOURCE_DIR}/../../phosphor-components/qml
    ${CMAKE_CURRENT_SOURCE_DIR}/../../phosphor-settings/qml
    ${CMAKE_CURRENT_SOURCE_DIR}/../../phosphor-style/qml)

# Each control of the four modules shows the pointer.
include(${CMAKE_CURRENT_SOURCE_DIR}/HoverTest.cmake)
phosphor_add_hover_test(test_hover
    ${CMAKE_CURRENT_SOURCE_DIR}/../qml
    ${CMAKE_CURRENT_SOURCE_DIR}/../../phosphor-components/qml
    ${CMAKE_CURRENT_SOURCE_DIR}/../../phosphor-settings/qml
    ${CMAKE_CURRENT_SOURCE_DIR}/../../phosphor-style/qml)

if(TARGET phosphor_design_translations AND TARGET Qt6::lupdate)
    phosphorcomponents_add_catalog_test(test_design_catalogs
        CATALOG phosphor-design
        TARGET phosphor_design_translations
        SOURCES ${_phosphor_design_qml}
    )
endif()
