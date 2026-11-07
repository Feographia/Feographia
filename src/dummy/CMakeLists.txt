# ****************************************************************************
#   Project:  Feographia
#   Purpose:  The application to work with the biblical text
#   Author:   NikitaFeodonit, nfeodonit@yandex.com
# ****************************************************************************
#     Copyright (c) 2017-2026 NikitaFeodonit
#
#     This file is part of the Feographia project.
#
#     This program is free software: you can redistribute it and/or modify
#     it under the terms of the GNU General Public License as published
#     by the Free Software Foundation, either version 3 of the License,
#     or (at your option) any later version.
#
#     This program is distributed in the hope that it will be useful,
#     but WITHOUT ANY WARRANTY; without even the implied warranty of
#     MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
#     See the GNU General Public License for more details.
#
#     You should have received a copy of the GNU General Public License
#     along with this program. If not, see <http://www.gnu.org/licenses/>.
# ****************************************************************************


#-----------------------------------------------------------------------
# TODO:
#-----------------------------------------------------------------------

set(dummy_NAME "dummy")

add_executable(${dummy_NAME} ${IOS_MACOSX_BUNDLE} "")

target_sources(${dummy_NAME}
  PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/dummy.cpp"
)

if(NOT MINGW AND NOT ANDROID AND NOT IOS
    AND NOT (APPLE AND CMAKE_GENERATOR MATCHES "Unix Makefiles"))
  set_target_properties(${dummy_NAME} PROPERTIES
    # Link all libraries into the target so as not to use LD_LIBRARY_PATH.
    LINK_WHAT_YOU_USE ON
  )
endif()

# litehtml
target_link_libraries(${dummy_NAME} PRIVATE
  litehtml
)

# RmlUi
target_link_libraries(${dummy_NAME} PRIVATE
  RmlUi::RmlUi
)

# Skia
target_link_libraries(${dummy_NAME} PRIVATE
  Skia::skshaper Skia::skunicode Skia::skia
)

# Dawn
target_link_libraries(${dummy_NAME} PRIVATE
  dawn::webgpu_dawn
)

# SDL3
target_link_libraries(${dummy_NAME} PRIVATE
  SDL3::SDL3
)

# POCO
target_link_libraries(${dummy_NAME} PRIVATE Poco::Foundation)

# spdlog
target_link_libraries(${dummy_NAME} PRIVATE spdlog::spdlog)

# fmt
target_link_libraries(${dummy_NAME} PRIVATE fmt::fmt)

# SQLiteCpp
target_link_libraries(${dummy_NAME} PRIVATE SQLiteCpp)

# ICU
target_link_libraries(${dummy_NAME} PRIVATE
  ICU::io ICU::i18n ICU::uc ICU::data
)


#-----------------------------------------------------------------------
# TODO:
#-----------------------------------------------------------------------

if(BUILD_TESTING)
  set(dummy_test_NAME "dummy_test")

  add_executable(${dummy_test_NAME} ${IOS_MACOSX_BUNDLE} "")

  target_sources(${dummy_test_NAME}
    PRIVATE
      "${CMAKE_CURRENT_LIST_DIR}/dummy_test.cpp"
  )

  if(NOT MINGW AND NOT ANDROID AND NOT IOS
      AND NOT (APPLE AND CMAKE_GENERATOR MATCHES "Unix Makefiles"))
    set_target_properties(${dummy_test_NAME} PROPERTIES
      # Link all libraries into the target so as not to use LD_LIBRARY_PATH.
      LINK_WHAT_YOU_USE ON
    )
  endif()

  add_test(NAME ${dummy_test_NAME} COMMAND ${dummy_test_NAME})
  set_tests_properties(${dummy_test_NAME} PROPERTIES
    PASS_REGULAR_EXPRESSION "\\[  PASSED  \\]"
  )
  set_tests_properties(${dummy_test_NAME} PROPERTIES
    FAIL_REGULAR_EXPRESSION "\\[  FAILED  \\]"
  )

  # GTest
  target_link_libraries(${dummy_test_NAME} PRIVATE
    GTest::gtest_main
  )

  # litehtml
  target_link_libraries(${dummy_test_NAME} PRIVATE
    litehtml
  )

  # RmlUi
  target_link_libraries(${dummy_test_NAME} PRIVATE
    RmlUi::RmlUi
  )

  # Skia
  target_link_libraries(${dummy_test_NAME} PRIVATE
    Skia::skshaper Skia::skunicode Skia::skia
  )

  # Dawn
  target_link_libraries(${dummy_test_NAME} PRIVATE
    dawn::webgpu_dawn
  )

  # SDL3
  target_link_libraries(${dummy_test_NAME} PRIVATE
    SDL3::SDL3
  )

  # POCO
  target_link_libraries(${dummy_test_NAME} PRIVATE Poco::Foundation)

  # spdlog
  target_link_libraries(${dummy_test_NAME} PRIVATE spdlog::spdlog)

  # fmt
  target_link_libraries(${dummy_test_NAME} PRIVATE fmt::fmt)

  # SQLiteCpp
  target_link_libraries(${dummy_test_NAME} PRIVATE SQLiteCpp)

  # ICU
  target_link_libraries(${dummy_test_NAME} PRIVATE
    ICU::io ICU::i18n ICU::uc ICU::data
  )
endif()
