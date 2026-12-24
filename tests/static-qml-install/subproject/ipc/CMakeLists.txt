# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later

find_package(PhosphorIpc CONFIG REQUIRED)

# The static module passes PhosphorIpc::PhosphorIpc on, so the link also needs
# that target in this directory.
add_executable(subproject_ipc ../../consumer/main.cpp)
target_link_libraries(subproject_ipc PRIVATE
    PhosphorDesign::PhosphorDesignQml PhosphorIpc::PhosphorIpcCore PhosphorIpc::PhosphorIpcQml)
