# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later
#
# External consumer verifying installed PhosphorDesign, PhosphorStyle and
# PhosphorSettings STATIC QML packages against a DESTDIR prefix.

cmake_minimum_required(VERSION 3.23)
project(PhosphorComponentsStaticQmlConsumer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.11 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)

# Find PhosphorStyle and PhosphorSettings first to also verify their transitive
# find_dependency(PhosphorDesign) and find_dependency(PhosphorControl).
find_package(PhosphorStyle CONFIG REQUIRED)
find_package(PhosphorSettings CONFIG REQUIRED)
find_package(PhosphorDesign CONFIG REQUIRED)

foreach(_package IN ITEMS PhosphorDesign PhosphorStyle PhosphorSettings)
    cmake_path(IS_PREFIX PHOSPHOR_EXPECTED_PREFIX "${${_package}_DIR}" NORMALIZE _from_prefix)
    if(NOT _from_prefix)
        message(FATAL_ERROR "${_package} came from ${${_package}_DIR}, not from ${PHOSPHOR_EXPECTED_PREFIX}")
    endif()
    if(NOT ${_package}_STATIC_QML_IMPORT_PATH)
        message(FATAL_ERROR "${_package}_STATIC_QML_IMPORT_PATH is empty")
    endif()
endforeach()

set(_modules
    PhosphorDesign::PhosphorDesignQml
    PhosphorStyle::PhosphorStyleQml
    PhosphorSettings::PhosphorSettingsQml
)
set(_plugins
    PhosphorDesignQmlplugin
    PhosphorStyleQmlplugin
    PhosphorSettingsQmlplugin
    PhosphorControlQmlplugin
)
set(_import_paths
    "${PhosphorDesign_STATIC_QML_IMPORT_PATH}"
    "${PhosphorStyle_STATIC_QML_IMPORT_PATH}"
    "${PhosphorSettings_STATIC_QML_IMPORT_PATH}"
    "${PhosphorControl_STATIC_QML_IMPORT_PATH}"
)
list(REMOVE_DUPLICATES _import_paths)

add_executable(static_qml_direct_link main.cpp)
target_link_libraries(static_qml_direct_link PRIVATE Qt6::Quick Qt6::QuickControls2 ${_modules} ${_plugins})

add_executable(static_qml_import_scan main.cpp)
target_link_libraries(static_qml_import_scan PRIVATE Qt6::Quick Qt6::QuickControls2 ${_modules})
set_target_properties(static_qml_import_scan PROPERTIES QT_QML_IMPORT_PATH "${_import_paths}")
qt_import_qml_plugins(static_qml_import_scan)

foreach(_program static_qml_direct_link static_qml_import_scan)
    target_compile_definitions(${_program} PRIVATE
        "MAIN_QML=\"${CMAKE_CURRENT_SOURCE_DIR}/main.qml\""
    )
endforeach()
