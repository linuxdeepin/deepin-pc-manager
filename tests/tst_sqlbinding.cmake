# SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
#
# SPDX-License-Identifier: GPL-3.0-or-later

find_package(Qt5 REQUIRED COMPONENTS Widgets DBus Sql)
find_package(Dtk REQUIRED COMPONENTS Widget)

add_executable(tst_sqlbinding
  tst_sqlbinding.cpp
  ${COMMON_DIR}/database/defenderdatabaseoperationbase.cpp
  ${COMMON_DIR}/database/trashcleanuninstallappsql.cpp
  ${SYSTEM_DAEMON_DIR}/localcache/securitypkgnamesql.cpp
)
target_include_directories(tst_sqlbinding PRIVATE
  ${COMMON_DIR}/database
  ${CMAKE_SOURCE_DIR}/deepin-pc-manager
  ${SYSTEM_DAEMON_DIR}/localcache
)
target_link_libraries(tst_sqlbinding PRIVATE
  Qt5::Core Qt5::Test Qt5::Widgets Qt5::DBus Qt5::Sql Dtk::Widget)
add_test(NAME sqlbinding COMMAND tst_sqlbinding)
