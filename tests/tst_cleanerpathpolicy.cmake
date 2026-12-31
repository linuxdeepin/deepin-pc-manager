# SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
#
# SPDX-License-Identifier: GPL-3.0-or-later

add_executable(tst_cleanerpathpolicy
  tst_cleanerpathpolicy.cpp
  ${COMMON_DIR}/cleanerpathpolicy.cpp
)
target_include_directories(tst_cleanerpathpolicy PRIVATE ${COMMON_DIR})

# common.h pulls in widgets and dtk headers
find_package(Qt5 REQUIRED COMPONENTS Widgets DBus)
find_package(Dtk REQUIRED COMPONENTS Widget)
target_link_libraries(tst_cleanerpathpolicy PRIVATE Qt5::Core Qt5::Test Qt5::Widgets Qt5::DBus Dtk::Widget)

add_test(NAME cleanerpathpolicy COMMAND tst_cleanerpathpolicy)
target_compile_definitions(tst_cleanerpathpolicy PRIVATE
  CLEANER_WHITE_JSON="${CMAKE_SOURCE_DIR}/deepin-pc-manager/cleanerwhite.json")
