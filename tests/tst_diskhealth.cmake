# SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
#
# SPDX-License-Identifier: GPL-3.0-or-later

find_package(Qt5 REQUIRED COMPONENTS DBus)

set(HOMEPAGE_DIR ${CMAKE_SOURCE_DIR}/deepin-pc-manager/src/window/modules/homepagecheck)

add_executable(tst_diskhealth tst_diskhealth.cpp ${HOMEPAGE_DIR}/diskhealth.cpp)
target_include_directories(tst_diskhealth PRIVATE ${HOMEPAGE_DIR})
target_link_libraries(tst_diskhealth PRIVATE Qt5::Core Qt5::Test Qt5::DBus)

# private bus, the real disks are never read
add_test(NAME diskhealth COMMAND ${PRIVATE_BUS} $<TARGET_FILE:tst_diskhealth>)
