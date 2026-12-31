# SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
#
# SPDX-License-Identifier: GPL-3.0-or-later

find_package(Qt5 REQUIRED COMPONENTS Widgets)
find_package(Dtk REQUIRED COMPONENTS Widget)

add_executable(tst_hoverball
  tst_hoverball.cpp
  ${SESSION_DAEMON_DIR}/window/modules/hoverballs/hoverballsprogress.cpp
  ${SESSION_DAEMON_DIR}/window/modules/hoverballs/hoverballsprogress.h
)
target_include_directories(tst_hoverball PRIVATE
  ${CMAKE_SOURCE_DIR}/deepin-pc-manager/src
  ${SESSION_DAEMON_DIR}/window/modules/hoverballs)
target_link_libraries(tst_hoverball PRIVATE Qt5::Core Qt5::Test Qt5::Widgets Dtk::Widget)
add_test(NAME hoverball
  COMMAND ${CMAKE_COMMAND} -E env QT_QPA_PLATFORM=offscreen $<TARGET_FILE:tst_hoverball>)
