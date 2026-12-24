# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later
#
# A project that builds phosphor-design from source and links an installed
# phosphor-libs, as the Nix package of a downstream library does. The directory
# ipc finds PhosphorIpc after phosphor-design found it.

cmake_minimum_required(VERSION 3.24)
project(PhosphorDesignSubproject VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.11 REQUIRED COMPONENTS Core Gui Qml Quick)

set(PHOSPHOR_COMPONENTS_QML_INSTALL OFF)
add_subdirectory(../../../libs/phosphor-design phosphor-design EXCLUDE_FROM_ALL)
add_subdirectory(ipc)
