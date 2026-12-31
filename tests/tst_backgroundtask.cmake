# SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
#
# SPDX-License-Identifier: GPL-3.0-or-later

find_package(Qt5 REQUIRED COMPONENTS Concurrent)

add_executable(tst_backgroundtask tst_backgroundtask.cpp)
target_include_directories(tst_backgroundtask PRIVATE ${SESSION_DAEMON_DIR}/window/modules/common)
target_link_libraries(tst_backgroundtask PRIVATE Qt5::Core Qt5::Test Qt5::Concurrent)
add_test(NAME backgroundtask COMMAND tst_backgroundtask)
