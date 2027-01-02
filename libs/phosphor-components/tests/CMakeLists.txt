# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later

# phosphorcomponents_add_test and the test isolation.
include(${CMAKE_CURRENT_LIST_DIR}/../../../cmake/PhosphorComponentsTesting.cmake)

# Every component loads in a plain engine with the static modules linked in,
# and org.phosphor.animation beside them where phosphor-libs is in the tree or
# installed (PHOSPHOR_LIBS_INSTALLED). Always, except for a configure of this
# library on its own.
phosphorcomponents_add_test(test_components_load
    PhosphorComponentsQml PhosphorComponentsQmlplugin PhosphorDesignQmlplugin)
string(JOIN "|" _phosphor_components_qml_joined ${_phosphor_components_qml})
target_compile_definitions(test_components_load PRIVATE
    PHOSPHOR_COMPONENTS_QML_FILES="${_phosphor_components_qml_joined}"
    PHOSPHOR_COMPONENTS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/..")
if(TARGET PhosphorAnimationQmlplugin)
    target_link_libraries(test_components_load PRIVATE PhosphorAnimationQmlplugin)
    target_compile_definitions(test_components_load PRIVATE PHOSPHOR_COMPONENTS_WITH_ANIMATION)
endif()

# A parameter row has the same layout inside a group as outside one, beside a
# preview column. The sections animate with org.phosphor.animation, so the test
# needs it.
if(TARGET PhosphorAnimationQmlplugin)
    find_package(Qt6 REQUIRED COMPONENTS QuickTest)
    phosphorcomponents_add_test(test_parameter_editor_layout
        PhosphorComponentsQml PhosphorComponentsQmlplugin PhosphorDesignQmlplugin
        PhosphorAnimationQmlplugin Qt6::QuickTest)

    # A component shows the text of its caller, such as a file name or a
    # shader error log, as plain text. The scene helper is the one of the
    # Phosphor.Design tests.
    phosphorcomponents_add_test(test_components_plain_text
        PhosphorComponentsQml PhosphorComponentsQmlplugin PhosphorDesignQmlplugin
        PhosphorAnimationQmlplugin Qt6::QuickTest)
    target_include_directories(test_components_plain_text PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../../phosphor-design/tests)

    phosphorcomponents_add_test(test_placement_components
        PhosphorComponentsQml PhosphorComponentsQmlplugin PhosphorDesignQmlplugin
        PhosphorAnimationQmlplugin Qt6::QuickTest)
    target_include_directories(test_placement_components PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../../phosphor-design/tests)
endif()

# The catalogs resolve, the English plural forms included.
if(TARGET phosphor_components_translations)
    phosphorcomponents_add_test(test_components_translations)
    target_compile_definitions(test_components_translations PRIVATE
        PHOSPHOR_COMPONENTS_QM_DIR="${CMAKE_CURRENT_BINARY_DIR}/..")
    add_dependencies(test_components_translations phosphor_components_translations)
endif()

if(TARGET phosphor_components_translations AND TARGET Qt6::lupdate)
    phosphorcomponents_add_catalog_test(test_components_catalogs
        CATALOG phosphor-components
        TARGET phosphor_components_translations
        SOURCES ${_phosphor_components_qml} ${_phosphor_components_js}
    )
endif()
