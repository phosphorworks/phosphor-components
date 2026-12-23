# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later
#
# phosphor_design_add_fonts(<target> [SOURCES])
#
# Adds the bundled fonts of Phosphor.Design (libs/phosphor-design/fonts) to the
# resources of <target>, and the include directory of <PhosphorDesign/Fonts.h>.
# The library calls it for each form of its module.
#
# With SOURCES it also adds the C++ files of the fonts. That is for a program
# that loads the QML files of the module from the source tree and does not link
# the module, such as a storybook. The program registers the type itself, before
# it loads QML, with AUTOMOC on:
#
#   qmlRegisterType<PhosphorDesign::DesignFonts>("Phosphor.Design", 1, 0, "DesignFonts");

include_guard(GLOBAL)

set(_PHOSPHOR_DESIGN_LIBRARY_DIR "${CMAKE_CURRENT_LIST_DIR}/../libs/phosphor-design")
cmake_path(NORMAL_PATH _PHOSPHOR_DESIGN_LIBRARY_DIR)
# The function runs in directories that do not see the variable above.
set_property(GLOBAL PROPERTY _PHOSPHOR_DESIGN_LIBRARY_DIR "${_PHOSPHOR_DESIGN_LIBRARY_DIR}")

function(phosphor_design_add_fonts target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "SOURCES" "" "")
    if(arg_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "phosphor_design_add_fonts: <target> [SOURCES], got: ${ARGN}")
    endif()
    get_property(_dir GLOBAL PROPERTY _PHOSPHOR_DESIGN_LIBRARY_DIR)
    qt_add_resources(${target} "${target}_fonts"
        PREFIX "/phosphor-design"
        BASE "${_dir}"
        FILES
            "${_dir}/fonts/manrope/manrope-medium.ttf"
            "${_dir}/fonts/manrope/manrope-semibold.ttf"
            "${_dir}/fonts/jetbrains-mono/JetBrainsMono-Medium.ttf"
            "${_dir}/fonts/jetbrains-mono/JetBrainsMono-SemiBold.ttf"
    )
    if(arg_SOURCES)
        target_sources(${target} PRIVATE
            "${_dir}/src/DesignFonts.h"
            "${_dir}/src/designfonts.cpp"
            "${_dir}/src/fonts.cpp"
        )
        target_include_directories(${target} PRIVATE "${_dir}/include" "${_dir}/src")
    endif()
endfunction()
