# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later
#
# phosphor-components: the QML components the Phosphor apps share, as the
# Phosphor.Components module (libs/phosphor-components). They build on
# phosphor-libs, the commit cmake/PhosphorComponentsDependencies.cmake pins.
#
# Standalone (`cmake --workflow --preset dev`) this tree adds phosphor-libs and
# then the library. An app that adds it as a subproject has added
# phosphor-libs already, and its pin is the one in use.

# 3.24: libs/phosphor-design asks for it (find_package with GLOBAL). The
# presets (CMakePresets.json) need 3.25.
cmake_minimum_required(VERSION 3.24)

project(PhosphorComponents VERSION 0.3.0 LANGUAGES C CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(PHOSPHOR_COMPONENTS_TOP_LEVEL ON)
else()
    set(PHOSPHOR_COMPONENTS_TOP_LEVEL OFF)
endif()

if(PHOSPHOR_COMPONENTS_TOP_LEVEL)
    set(CMAKE_CXX_STANDARD 23)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)
    set(CMAKE_AUTOMOC_PARALLEL_ENABLED ON)

    find_program(CCACHE_PROGRAM ccache)
    if(CCACHE_PROGRAM)
        set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
        set(CMAKE_C_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
    endif()

    set(QT_MIN_VERSION "6.11.0")
    set(KF_MIN_VERSION "6.26.0")
    find_package(ECM ${KF_MIN_VERSION} REQUIRED NO_MODULE)
    set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

    option(BUILD_TESTING "Build the test suite" OFF)

    include(KDEInstallDirs)
    include(KDECMakeSettings)
    include(KDECompilerSettings NO_POLICY_SCOPE)
    include(FeatureSummary)

    add_compile_definitions(QT_NO_CAST_FROM_ASCII)

    include(KDEClangFormat)
    file(GLOB_RECURSE PHOSPHOR_COMPONENTS_CLANG_FORMAT_FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/libs/*.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/libs/*.h
    )
    kde_clang_format(${PHOSPHOR_COMPONENTS_CLANG_FORMAT_FILES})
endif()

# The libraries' tests build only in this repository's own build, or in a
# library configured on its own. An app or the workspace superbuild that adds
# the tree never builds them: each repository runs only its own tests.
if(BUILD_TESTING AND PHOSPHOR_COMPONENTS_TOP_LEVEL)
    set(PHOSPHOR_COMPONENTS_TESTS ON)
else()
    set(PHOSPHOR_COMPONENTS_TESTS OFF)
endif()

if(NOT DEFINED QT_MIN_VERSION)
    set(QT_MIN_VERSION "6.11.0")
endif()

find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)
# Its own package: a missing component would mark Qt6 itself as not found.
find_package(Qt6LinguistTools ${QT_MIN_VERSION} QUIET)

qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/PhosphorComponentsDependencies.cmake")
phosphor_components_add_phosphor_libs()
# The suite folder's name (PHOSPHOR_SUITE_DIRECTORY_NAME), defined once in
# phosphor-libs: the catalog installs into the suite's shared translations.
include("${PHOSPHOR_LIBS_CMAKE_DIR}/PhosphorSuite.cmake")
list(APPEND CMAKE_MODULE_PATH "${PHOSPHOR_LIBS_CMAKE_DIR}")

add_subdirectory(libs/phosphor-design)     # Phosphor.Design: tokens, motion types and components
add_subdirectory(libs/phosphor-style)      # Phosphor.Style: the Qt Quick Controls style, on Phosphor.Design
add_subdirectory(libs/phosphor-components) # Phosphor.Components QML module and its catalog

if(NOT TARGET PhosphorControl::PhosphorControl AND PHOSPHOR_LIBS_INSTALLED)
    find_package(PhosphorControl CONFIG REQUIRED GLOBAL)
endif()
if(TARGET PhosphorControl::PhosphorControl)
    add_subdirectory(libs/phosphor-settings) # Phosphor.Settings: Kirigami-free settings shell on Phosphor.Design and PhosphorControl
endif()

if(PHOSPHOR_COMPONENTS_TESTS)
    add_subdirectory(tests/static-qml-install)
endif()

if(PHOSPHOR_COMPONENTS_TOP_LEVEL)
    # Every test of this tree runs with the test isolation of phosphor-libs.
    # Last, so that it sees every test.
    if(PHOSPHOR_COMPONENTS_TESTS)
        include(PhosphorTestIsolation)
        phosphor_check_test_isolation(EXCLUDE phosphor_components_static_qml_install)
    endif()

    feature_summary(WHAT REQUIRED_PACKAGES_FOUND REQUIRED_PACKAGES_NOT_FOUND
                         OPTIONAL_PACKAGES_FOUND OPTIONAL_PACKAGES_NOT_FOUND
                    FATAL_ON_MISSING_REQUIRED_PACKAGES)
endif()
