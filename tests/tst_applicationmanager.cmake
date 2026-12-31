# SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
#
# SPDX-License-Identifier: GPL-3.0-or-later

find_package(Qt5 REQUIRED COMPONENTS DBus)

add_executable(tst_applicationmanager
  tst_applicationmanager.cpp
  ${SESSION_DAEMON_DIR}/window/modules/common/applicationmanager.cpp
)
target_include_directories(tst_applicationmanager PRIVATE
  ${SESSION_DAEMON_DIR}/window/modules/common
  ${CMAKE_SOURCE_DIR}/deepin-pc-manager/src
  ${CMAKE_SOURCE_DIR}/deepin-pc-manager
  ${SESSION_DAEMON_DIR}
)
target_link_libraries(tst_applicationmanager PRIVATE Qt5::Core Qt5::Test Qt5::DBus)

# private bus, the real desktop services are never touched
add_test(NAME applicationmanager
  COMMAND ${PRIVATE_BUS} $<TARGET_FILE:tst_applicationmanager>)
