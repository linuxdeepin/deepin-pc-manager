# SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
#
# SPDX-License-Identifier: GPL-3.0-or-later

find_package(Qt5 REQUIRED COMPONENTS Core Test)

set(COMMON_DIR ${CMAKE_SOURCE_DIR}/deepin-pc-manager/src/window/modules/common)
set(SESSION_DAEMON_DIR
  ${CMAKE_SOURCE_DIR}/deepin-pc-manager-server/deepin-pc-manager-session-daemon)
set(SYSTEM_DAEMON_DIR
  ${CMAKE_SOURCE_DIR}/deepin-pc-manager-server/deepin-pc-manager-system-daemon)

# private bus that can not start the installed services, the real system bus is out of reach too
set(PRIVATE_BUS ${CMAKE_COMMAND} -E env DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent
  dbus-run-session --config-file=${CMAKE_CURRENT_SOURCE_DIR}/test-bus.conf --)

# every test is declared in its own tst_<name>.cmake
file(GLOB TEST_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tst_*.cmake)
foreach(TEST_FILE ${TEST_FILES})
  include(${TEST_FILE})
endforeach()
