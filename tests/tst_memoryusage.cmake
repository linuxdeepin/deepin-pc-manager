# SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
#
# SPDX-License-Identifier: GPL-3.0-or-later

set(HOVERBALLS_DIR ${SESSION_DAEMON_DIR}/window/modules/hoverballs)

add_executable(tst_memoryusage tst_memoryusage.cpp ${HOVERBALLS_DIR}/memoryusage.cpp)
target_include_directories(tst_memoryusage PRIVATE ${HOVERBALLS_DIR})
target_link_libraries(tst_memoryusage PRIVATE Qt5::Core Qt5::Test)
add_test(NAME memoryusage COMMAND tst_memoryusage)
