# SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
#
# SPDX-License-Identifier: GPL-3.0-or-later

find_package(Qt5 REQUIRED COMPONENTS DBus)

find_package(PkgConfig REQUIRED)
pkg_check_modules(TestGSettings REQUIRED IMPORTED_TARGET gsettings-qt)

add_executable(tst_settingsinvoker
  tst_settingsinvoker.cpp
  ${COMMON_DIR}/invokers/deepindefendersettingsInvoker.cpp
  ${COMMON_DIR}/invokers/deepindefendersettingsInvoker.h
)
target_include_directories(tst_settingsinvoker PRIVATE ${COMMON_DIR} ${COMMON_DIR}/invokers)
target_link_libraries(tst_settingsinvoker PRIVATE
  Qt5::Core Qt5::Test Qt5::DBus PkgConfig::TestGSettings)
target_compile_definitions(tst_settingsinvoker PRIVATE
  SCHEMA_DIR="${CMAKE_SOURCE_DIR}/deepin-pc-manager/schemas")
add_test(NAME settingsinvoker COMMAND tst_settingsinvoker)
