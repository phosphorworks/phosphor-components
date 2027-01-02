# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later
#
# phosphor-settings: the Phosphor.Settings QML module.
#
#   * PhosphorSettingsQml (PhosphorSettings::PhosphorSettingsQml): the module
#     as a STATIC QML library, installed and exported as
#     PhosphorSettingsConfig.cmake. A host links it together with
#     PhosphorSettingsQmlplugin, PhosphorDesignQmlplugin,
#     PhosphorStyleQmlplugin and PhosphorControlQmlplugin.
#   * PhosphorSettingsQmlShared: the same module as a plugin that a program
#     loads from a QML import directory (PHOSPHOR_COMPONENTS_QML_INSTALL),
#     installed with phosphor-libs' phosphor_install_qml_module().
#
# Strings go through qsTr() into translations/phosphor-settings_<lang>.ts,
# installed to the suite's shared share/phosphor-works/translations.

cmake_minimum_required(VERSION 3.24)

set(PHOSPHORSETTINGS_VERSION "0.1.0")

if(DEFINED QT_MIN_VERSION)
    set(PHOSPHORSETTINGS_QT_MIN ${QT_MIN_VERSION})
else()
    set(PHOSPHORSETTINGS_QT_MIN "6.11.0")
endif()

if(NOT PROJECT_VERSION)
    project(PhosphorSettings VERSION ${PHOSPHORSETTINGS_VERSION} LANGUAGES CXX)
    set(CMAKE_CXX_STANDARD 23)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_AUTOMOC ON)
endif()

find_package(Qt6 ${PHOSPHORSETTINGS_QT_MIN} REQUIRED COMPONENTS Core Qml Quick QuickControls2)
# Its own package: a missing component would mark Qt6 itself as not found.
find_package(Qt6LinguistTools ${PHOSPHORSETTINGS_QT_MIN} QUIET)
qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# AUTOMOC creates each target's <target>_autogen/include during the build, and
# the resource object libraries qt_add_qml_module adds compile with that path
# before it exists, so -Wmissing-include-dirs fires in a clean build.
set_property(DIRECTORY APPEND PROPERTY COMPILE_OPTIONS "-Wno-missing-include-dirs")

if(NOT DEFINED KDE_INSTALL_QMLDIR)
    include(GNUInstallDirs)
    set(KDE_INSTALL_QMLDIR ${CMAKE_INSTALL_LIBDIR}/qt6/qml)
endif()
if(NOT DEFINED KDE_INSTALL_DATADIR)
    include(GNUInstallDirs)
    set(KDE_INSTALL_DATADIR ${CMAKE_INSTALL_DATADIR})
endif()
if(NOT DEFINED KDE_INSTALL_LIBDIR OR KDE_INSTALL_LIBDIR STREQUAL "")
    include(GNUInstallDirs)
    set(KDE_INSTALL_LIBDIR ${CMAKE_INSTALL_LIBDIR})
endif()

# ═══════════════════════════════════════════════════════════════════════════════
# The module
# ═══════════════════════════════════════════════════════════════════════════════

set(_phosphor_settings_qml
    qml/Phosphor/Settings/AboutPage.qml
    qml/Phosphor/Settings/ChipList.qml
    qml/Phosphor/Settings/ColumnExtensionSlot.qml
    qml/Phosphor/Settings/ConfigFilesSection.qml
    qml/Phosphor/Settings/CurveDialog.qml
    qml/Phosphor/Settings/Curves.qml
    qml/Phosphor/Settings/DiscardChangesDialog.qml
    qml/Phosphor/Settings/ExtensionFrame.qml
    qml/Phosphor/Settings/ExtensionSlot.qml
    qml/Phosphor/Settings/ModulePage.qml
    qml/Phosphor/Settings/OwnValueList.qml
    qml/Phosphor/Settings/PageHost.qml
    qml/Phosphor/Settings/PairList.qml
    qml/Phosphor/Settings/SettingsAppWindow.qml
    qml/Phosphor/Settings/SettingsBreadcrumbs.qml
    qml/Phosphor/Settings/SettingsFlickable.qml
    qml/Phosphor/Settings/SettingsSidebar.qml
    qml/Phosphor/Settings/ShortcutTablePage.qml
    qml/Phosphor/Settings/TabExtensionSlot.qml
    qml/Phosphor/Settings/UnsavedChangesFooter.qml
)
set(_phosphor_settings_js
    qml/Phosphor/Settings/EasingMath.js
    qml/Phosphor/Settings/LoaderHelpers.js
    qml/Phosphor/Settings/SearchAnchorHelpers.js
    qml/Phosphor/Settings/SpringMath.js
)
set_source_files_properties(qml/Phosphor/Settings/Curves.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
foreach(_qml IN LISTS _phosphor_settings_qml _phosphor_settings_js)
    get_filename_component(_qml_basename ${_qml} NAME)
    set_source_files_properties(${_qml} PROPERTIES QT_RESOURCE_ALIAS ${_qml_basename})
endforeach()

if(NOT TARGET PhosphorDesign::PhosphorDesignQml)
    find_package(PhosphorDesign CONFIG REQUIRED GLOBAL)
endif()
if(NOT TARGET PhosphorStyle::PhosphorStyleQml)
    find_package(PhosphorStyle CONFIG REQUIRED GLOBAL)
endif()
if(NOT TARGET PhosphorControl::PhosphorControlQml)
    find_package(PhosphorControl CONFIG REQUIRED GLOBAL)
endif()

set(_phosphor_settings_static_import_paths "${CMAKE_BINARY_DIR}/qml")
if(PhosphorDesign_STATIC_QML_IMPORT_PATH)
    list(APPEND _phosphor_settings_static_import_paths "${PhosphorDesign_STATIC_QML_IMPORT_PATH}")
endif()
if(PhosphorStyle_STATIC_QML_IMPORT_PATH)
    list(APPEND _phosphor_settings_static_import_paths "${PhosphorStyle_STATIC_QML_IMPORT_PATH}")
endif()
if(PhosphorControl_STATIC_QML_IMPORT_PATH)
    list(APPEND _phosphor_settings_static_import_paths "${PhosphorControl_STATIC_QML_IMPORT_PATH}")
endif()
list(REMOVE_DUPLICATES _phosphor_settings_static_import_paths)

qt_add_qml_module(PhosphorSettingsQml
    URI Phosphor.Settings
    VERSION 1.0
    STATIC
    IMPORT_PATH ${_phosphor_settings_static_import_paths}
    QML_FILES ${_phosphor_settings_qml} ${_phosphor_settings_js}
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/Phosphor/Settings
)
if(NOT COMMAND phosphor_install_static_qml_module)
    find_package(PhosphorPaths REQUIRED)
endif()
add_library(PhosphorSettings::PhosphorSettingsQml ALIAS PhosphorSettingsQml)
target_link_libraries(PhosphorSettingsQml
    PUBLIC
        Qt6::Qml
        Qt6::Quick
        PhosphorDesign::PhosphorDesignQml
        PhosphorStyle::PhosphorStyleQml
        PhosphorControl::PhosphorControlQml
)
if(TARGET PhosphorControlQml)
    add_dependencies(PhosphorSettingsQml PhosphorControlQml)
endif()

set(_cmake_dir "${KDE_INSTALL_LIBDIR}/cmake/PhosphorSettings")
phosphor_install_static_qml_module(PhosphorSettingsQml EXPORT PhosphorSettingsTargets)
phosphor_install_devel(EXPORT PhosphorSettingsTargets
    FILE PhosphorSettingsTargets.cmake
    NAMESPACE PhosphorSettings::
    DESTINATION ${_cmake_dir}
)

set(PC_PACKAGE "PhosphorSettings")
set(PC_TARGET "PhosphorSettingsQml")
set(PC_PLUGIN "PhosphorSettingsQmlplugin")
set(PC_PACKAGES "PhosphorDesign PhosphorStyle PhosphorControl")

include(CMakePackageConfigHelpers)
phosphor_static_qml_import_dir(PHOSPHOR_STATIC_QML_IMPORT_DIR)
configure_package_config_file(
    "${CMAKE_CURRENT_LIST_DIR}/../../cmake/PhosphorComponentsQmlConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/PhosphorSettingsConfig.cmake"
    INSTALL_DESTINATION ${_cmake_dir}
    PATH_VARS PHOSPHOR_STATIC_QML_IMPORT_DIR
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/PhosphorSettingsConfigVersion.cmake"
    VERSION ${PHOSPHORSETTINGS_VERSION}
    COMPATIBILITY SameMajorVersion
)
phosphor_install_devel(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/PhosphorSettingsConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/PhosphorSettingsConfigVersion.cmake"
    DESTINATION ${_cmake_dir}
)

option(PHOSPHOR_COMPONENTS_QML_INSTALL "Also build each QML module as an installed plugin" ON)
if(PHOSPHOR_COMPONENTS_QML_INSTALL)
    set(_phosphor_settings_shared_import_paths "${CMAKE_BINARY_DIR}/qml_install")
    if(PhosphorDesign_STATIC_QML_IMPORT_PATH)
        list(APPEND _phosphor_settings_shared_import_paths "${PhosphorDesign_STATIC_QML_IMPORT_PATH}")
    endif()
    if(PhosphorStyle_STATIC_QML_IMPORT_PATH)
        list(APPEND _phosphor_settings_shared_import_paths "${PhosphorStyle_STATIC_QML_IMPORT_PATH}")
    endif()
    if(PhosphorControl_STATIC_QML_IMPORT_PATH)
        list(APPEND _phosphor_settings_shared_import_paths "${PhosphorControl_STATIC_QML_IMPORT_PATH}")
    endif()
    list(REMOVE_DUPLICATES _phosphor_settings_shared_import_paths)

    qt_add_qml_module(PhosphorSettingsQmlShared
        URI Phosphor.Settings
        VERSION 1.0
        SHARED
        IMPORT_PATH ${_phosphor_settings_shared_import_paths}
        QML_FILES ${_phosphor_settings_qml} ${_phosphor_settings_js}
        OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml_install/Phosphor/Settings
    )
    target_link_libraries(PhosphorSettingsQmlShared
        PUBLIC
            Qt6::Qml
            Qt6::Quick
    )
    set_target_properties(PhosphorSettingsQmlShared PROPERTIES
        VERSION ${PHOSPHORSETTINGS_VERSION}
        SOVERSION 0
    )
    if(TARGET PhosphorDesignQmlShared)
        add_dependencies(PhosphorSettingsQmlShared PhosphorDesignQmlShared)
    endif()
    if(TARGET PhosphorStyleQmlShared)
        add_dependencies(PhosphorSettingsQmlShared PhosphorStyleQmlShared)
    endif()
    if(TARGET PhosphorControlQmlShared)
        add_dependencies(PhosphorSettingsQmlShared PhosphorControlQmlShared)
    endif()
    phosphor_install_qml_module(PhosphorSettingsQmlShared)
endif()

# ═══════════════════════════════════════════════════════════════════════════════
# Translations
# ═══════════════════════════════════════════════════════════════════════════════

file(GLOB PHOSPHOR_SETTINGS_TS_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/translations/phosphor-settings_*.ts")

if(TARGET Qt6::lupdate)
    add_custom_target(phosphor-settings-update-ts
        COMMENT "Updating the phosphor-settings catalogs from the QML (lupdate)"
        COMMAND Qt6::lupdate -no-obsolete ${_phosphor_settings_qml} ${_phosphor_settings_js} -ts ${PHOSPHOR_SETTINGS_TS_FILES}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
endif()

if(TARGET Qt6::lrelease AND PHOSPHOR_SETTINGS_TS_FILES)
    qt_add_lrelease(
        LRELEASE_TARGET phosphor_settings_translations
        TS_FILES ${PHOSPHOR_SETTINGS_TS_FILES}
        QM_FILES_OUTPUT_VARIABLE PHOSPHOR_SETTINGS_QM_FILES
    )
    install(FILES ${PHOSPHOR_SETTINGS_QM_FILES}
        DESTINATION ${KDE_INSTALL_DATADIR}/${PHOSPHOR_SUITE_DIRECTORY_NAME}/translations)
endif()

# ═══════════════════════════════════════════════════════════════════════════════
# Tests
# ═══════════════════════════════════════════════════════════════════════════════

if(CMAKE_PROJECT_NAME STREQUAL "PhosphorSettings" OR PHOSPHOR_COMPONENTS_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
