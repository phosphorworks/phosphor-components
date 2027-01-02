# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later

# 3.24 for find_package(... GLOBAL).
cmake_minimum_required(VERSION 3.24)

# Library version. Bumped on each release.
set(PHOSPHORDESIGN_VERSION "0.1.0")

# Qt minimum, taken from the top-level project when there is one.
if(DEFINED QT_MIN_VERSION)
    set(PHOSPHORDESIGN_QT_MIN ${QT_MIN_VERSION})
else()
    set(PHOSPHORDESIGN_QT_MIN "6.11.0")
endif()

# Configured on its own (no project() yet): become a project. In the
# phosphor-components tree, or in an app's tree, the top-level project is kept.
if(NOT PROJECT_VERSION)
    project(PhosphorDesign VERSION ${PHOSPHORDESIGN_VERSION} LANGUAGES CXX)
    set(CMAKE_CXX_STANDARD 23)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_AUTOMOC ON)
endif()

find_package(Qt6 ${PHOSPHORDESIGN_QT_MIN} REQUIRED COMPONENTS Core Gui Qml Quick)
# Its own package: a missing component would mark Qt6 itself as not found.
find_package(Qt6LinguistTools ${PHOSPHORDESIGN_QT_MIN} QUIET)
qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# AUTOMOC creates each target's <target>_autogen/include during the build, and
# the resource object libraries qt_add_qml_module adds compile with that path
# before it exists, so -Wmissing-include-dirs fires in a clean build. The same
# suppression as every other directory of the suite that builds a QML module.
set_property(DIRECTORY APPEND PROPERTY COMPILE_OPTIONS "-Wno-missing-include-dirs")

if(NOT DEFINED KDE_INSTALL_QMLDIR)
    include(GNUInstallDirs)
    set(KDE_INSTALL_QMLDIR ${CMAKE_INSTALL_LIBDIR}/qt6/qml)
endif()

include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/PhosphorComponentsQmlModule.cmake)

# ═══════════════════════════════════════════════════════════════════════════════
# Phosphor.Design: the tokens, the motion types and the components
# ═══════════════════════════════════════════════════════════════════════════════
#
# Every file of the module, sorted. The static module, the installed plugin, the
# install rule and the load test all read this one list. A new file also goes
# into qml/Phosphor/Design/qmldir, which the storybook reads.

set(_phosphor_design_qml
    qml/Phosphor/Design/AnswerButton.qml
    qml/Phosphor/Design/AppButton.qml
    qml/Phosphor/Design/AppStrip.qml
    qml/Phosphor/Design/AreaEditor.qml
    qml/Phosphor/Design/Artwork.qml
    qml/Phosphor/Design/Avatar.qml
    qml/Phosphor/Design/Badge.qml
    qml/Phosphor/Design/BarChip.qml
    qml/Phosphor/Design/Bars.qml
    qml/Phosphor/Design/BigSlider.qml
    qml/Phosphor/Design/Chip.qml
    qml/Phosphor/Design/ColorButton.qml
    qml/Phosphor/Design/ColorPicker.qml
    qml/Phosphor/Design/ConfigFilesList.qml
    qml/Phosphor/Design/ContextMenu.qml
    qml/Phosphor/Design/ControlIcon.qml
    qml/Phosphor/Design/CurveEditor.qml
    qml/Phosphor/Design/DialogCard.qml
    qml/Phosphor/Design/Dock.qml
    qml/Phosphor/Design/DropZone.qml
    qml/Phosphor/Design/EmptyState.qml
    qml/Phosphor/Design/ExpandRow.qml
    qml/Phosphor/Design/Fade.qml
    qml/Phosphor/Design/FieldMenu.qml
    qml/Phosphor/Design/FileConflict.qml
    qml/Phosphor/Design/FilePicker.qml
    qml/Phosphor/Design/FindBar.qml
    qml/Phosphor/Design/FlowSpring.qml
    qml/Phosphor/Design/FocusRing.qml
    qml/Phosphor/Design/HeldKeys.qml
    qml/Phosphor/Design/Icon.qml
    qml/Phosphor/Design/IconButton.qml
    qml/Phosphor/Design/Icons.qml
    qml/Phosphor/Design/InlineMessage.qml
    qml/Phosphor/Design/InputField.qml
    qml/Phosphor/Design/Keycap.qml
    qml/Phosphor/Design/LayoutCard.qml
    qml/Phosphor/Design/LayoutPreview.qml
    qml/Phosphor/Design/ListPopup.qml
    qml/Phosphor/Design/ListRow.qml
    qml/Phosphor/Design/MenuDivider.qml
    qml/Phosphor/Design/MenuEntry.qml
    qml/Phosphor/Design/MenuPanel.qml
    qml/Phosphor/Design/Meter.qml
    qml/Phosphor/Design/Metrics.qml
    qml/Phosphor/Design/MonthGrid.qml
    qml/Phosphor/Design/Motion.qml
    qml/Phosphor/Design/NavList.qml
    qml/Phosphor/Design/NotificationCard.qml
    qml/Phosphor/Design/Osd.qml
    qml/Phosphor/Design/Palette.qml
    qml/Phosphor/Design/PanelHeader.qml
    qml/Phosphor/Design/PanelPage.qml
    qml/Phosphor/Design/ParamRow.qml
    qml/Phosphor/Design/PathBar.qml
    qml/Phosphor/Design/PathList.qml
    qml/Phosphor/Design/PickerStrip.qml
    qml/Phosphor/Design/PreviewFrame.qml
    qml/Phosphor/Design/PushButton.qml
    qml/Phosphor/Design/ReleaseNotes.qml
    qml/Phosphor/Design/ReorderList.qml
    qml/Phosphor/Design/ResetButton.qml
    qml/Phosphor/Design/ResizeHandles.qml
    qml/Phosphor/Design/ScreenBar.qml
    qml/Phosphor/Design/ScreenMap.qml
    qml/Phosphor/Design/Scrim.qml
    qml/Phosphor/Design/SearchField.qml
    qml/Phosphor/Design/Segmented.qml
    qml/Phosphor/Design/SettingColumnsRow.qml
    qml/Phosphor/Design/SettingGroup.qml
    qml/Phosphor/Design/SettingRow.qml
    qml/Phosphor/Design/SettingSection.qml
    qml/Phosphor/Design/ShellBody.qml
    qml/Phosphor/Design/ShortcutField.qml
    qml/Phosphor/Design/ShortcutTable.qml
    qml/Phosphor/Design/SnapSpring.qml
    qml/Phosphor/Design/Sparkline.qml
    qml/Phosphor/Design/Spinner.qml
    qml/Phosphor/Design/SplitHandle.qml
    qml/Phosphor/Design/StableRepeater.qml
    qml/Phosphor/Design/StatusMark.qml
    qml/Phosphor/Design/Stepper.qml
    qml/Phosphor/Design/StretchIndicator.qml
    qml/Phosphor/Design/SummaryTree.qml
    qml/Phosphor/Design/Surface.qml
    qml/Phosphor/Design/SwatchPicker.qml
    qml/Phosphor/Design/TabStrip.qml
    qml/Phosphor/Design/TaskRow.qml
    qml/Phosphor/Design/TextMenu.qml
    qml/Phosphor/Design/TextMenus.qml
    qml/Phosphor/Design/Theme.qml
    qml/Phosphor/Design/Tile.qml
    qml/Phosphor/Design/Tint.qml
    qml/Phosphor/Design/Toast.qml
    qml/Phosphor/Design/TrailSpring.qml
    qml/Phosphor/Design/TriggerList.qml
    qml/Phosphor/Design/Visualizer.qml
    qml/Phosphor/Design/WindowFrame.qml
    qml/Phosphor/Design/WindowRow.qml
    qml/Phosphor/Design/WindowTab.qml
    qml/Phosphor/Design/WindowThumb.qml
    qml/Phosphor/Design/WorkspaceStrip.qml
    qml/Phosphor/Design/ZoneFrame.qml
)

# DesktopAppearance, one of the C++ types of the module, reads the appearance of
# the desktop shell over phosphor-ipc. A phosphor-libs subproject makes the
# target. With an installed phosphor-libs, or a library configured on its own,
# the package is found here. The static module passes the link on, so each
# directory that links the module must see the target: it is global. GLOBAL makes
# each target of the package global. With only some of them global,
# find_package(PhosphorIpc) fails in every other directory of the build.
if(NOT TARGET PhosphorIpc::PhosphorIpc)
    find_package(PhosphorIpc CONFIG REQUIRED GLOBAL)
endif()
phosphor_components_add_qml_module(Design
    URI Phosphor.Design
    LIBRARY_VERSION ${PHOSPHORDESIGN_VERSION}
    QML_FILES ${_phosphor_design_qml}
    SINGLETONS
        qml/Phosphor/Design/HeldKeys.qml
        qml/Phosphor/Design/Icons.qml
        qml/Phosphor/Design/Metrics.qml
        qml/Phosphor/Design/Motion.qml
        qml/Phosphor/Design/TextMenus.qml
        qml/Phosphor/Design/Theme.qml
    SOURCES
        src/DesktopAppearance.h
        src/desktopappearance.cpp
        src/DesktopAppearanceSource.h
        src/desktopappearancesource.cpp
        src/DesignFonts.h
        src/designfonts.cpp
        src/ReturnKey.h
        src/returnkey.cpp
        src/fonts.cpp
    LIBRARIES PhosphorIpc::PhosphorIpc
    PACKAGES PhosphorIpc
)

# ═══════════════════════════════════════════════════════════════════════════════
# The bundled fonts: Manrope and JetBrains Mono (fonts/README.md)
# ═══════════════════════════════════════════════════════════════════════════════
#
# The font files are in the resources of the module, and <PhosphorDesign/Fonts.h>
# is the C++ side for a program that links the static module, or for a plugin that
# links the shared one, so that its process has one copy.

include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/PhosphorDesignFonts.cmake)
if(NOT DEFINED KDE_INSTALL_INCLUDEDIR)
    include(GNUInstallDirs)
    set(KDE_INSTALL_INCLUDEDIR ${CMAKE_INSTALL_INCLUDEDIR})
endif()
phosphor_design_add_fonts(PhosphorDesignQml)
target_link_libraries(PhosphorDesignQml PUBLIC Qt6::Gui)
target_include_directories(PhosphorDesignQml PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${KDE_INSTALL_INCLUDEDIR}>)
if(TARGET PhosphorDesignQmlShared)
    phosphor_design_add_fonts(PhosphorDesignQmlShared)
    target_link_libraries(PhosphorDesignQmlShared PRIVATE Qt6::Gui)
    target_include_directories(PhosphorDesignQmlShared PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
    target_compile_definitions(PhosphorDesignQmlShared
        PRIVATE PHOSPHORDESIGN_BUILD_SHARED
        INTERFACE PHOSPHORDESIGN_USE_SHARED)
endif()
phosphor_install_devel(FILES include/PhosphorDesign/Fonts.h DESTINATION ${KDE_INSTALL_INCLUDEDIR}/PhosphorDesign)

# The license of each font, with the copyright line of its project. An app that
# builds this source tree with PHOSPHOR_EMBED_APP gets the two files in its own
# license directory. An installed copy has them in share/licenses/phosphor-libs.
phosphor_install_notice("${CMAKE_CURRENT_SOURCE_DIR}/fonts/manrope/OFL.txt" RENAME LICENSE.Manrope)
phosphor_install_notice("${CMAKE_CURRENT_SOURCE_DIR}/fonts/jetbrains-mono/OFL.txt" RENAME LICENSE.JetBrainsMono)

# ═══════════════════════════════════════════════════════════════════════════════
# Translations
# ═══════════════════════════════════════════════════════════════════════════════
#
# The English catalog is compiled too: it holds the English plural forms of the
# qsTr() calls that pass a count.
#
# Each app builds this library, so the catalogs install only with the library
# itself. An app that embeds the library and loads the catalog makes its program
# depend on the target phosphor_design_translations, and installs the files of the
# global property PHOSPHOR_DESIGN_QM_FILES. Both exist only when CMake finds the
# Qt Linguist tools.

file(GLOB PHOSPHOR_DESIGN_TS_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/translations/phosphor-design_*.ts")

if(TARGET Qt6::lupdate)
    add_custom_target(phosphor-design-update-ts
        COMMENT "Updating the phosphor-design catalogs from the QML (lupdate)"
        COMMAND Qt6::lupdate -no-obsolete ${_phosphor_design_qml} -ts ${PHOSPHOR_DESIGN_TS_FILES}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
endif()

if(TARGET Qt6::lrelease AND PHOSPHOR_DESIGN_TS_FILES)
    qt_add_lrelease(
        LRELEASE_TARGET phosphor_design_translations
        TS_FILES ${PHOSPHOR_DESIGN_TS_FILES}
        QM_FILES_OUTPUT_VARIABLE PHOSPHOR_DESIGN_QM_FILES
    )
    set_property(GLOBAL PROPERTY PHOSPHOR_DESIGN_QM_FILES ${PHOSPHOR_DESIGN_QM_FILES})

    # An app can add this directory before it includes PhosphorSuite.cmake. The
    # variable with the name of the suite is not set then, but the property is.
    get_property(_phosphor_design_suite GLOBAL PROPERTY PHOSPHOR_SUITE_DIRECTORY_NAME)
    if(NOT DEFINED KDE_INSTALL_DATADIR)
        include(GNUInstallDirs)
        set(KDE_INSTALL_DATADIR ${CMAKE_INSTALL_DATADIR})
    endif()
    phosphor_install_devel(FILES ${PHOSPHOR_DESIGN_QM_FILES}
        DESTINATION ${KDE_INSTALL_DATADIR}/${_phosphor_design_suite}/translations)
endif()

# ═══════════════════════════════════════════════════════════════════════════════
# Tests
# ═══════════════════════════════════════════════════════════════════════════════

if(CMAKE_PROJECT_NAME STREQUAL "PhosphorDesign" OR PHOSPHOR_COMPONENTS_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
