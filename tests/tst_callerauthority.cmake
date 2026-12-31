# SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
#
# SPDX-License-Identifier: GPL-3.0-or-later

find_package(Qt5 REQUIRED COMPONENTS DBus)

add_executable(tst_callerauthority
  tst_callerauthority.cpp
  ${SYSTEM_DAEMON_DIR}/authority/callerauthority.cpp
)
target_include_directories(tst_callerauthority PRIVATE ${SYSTEM_DAEMON_DIR}/authority)
target_link_libraries(tst_callerauthority PRIVATE Qt5::Core Qt5::Test Qt5::DBus)

# the test uses the private session bus also as system bus, the real polkit is never asked
add_test(NAME callerauthority
  COMMAND ${PRIVATE_BUS} $<TARGET_FILE:tst_callerauthority>)
