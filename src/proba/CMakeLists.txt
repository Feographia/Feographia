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

set(fg_proba_lib_NAME "fg_proba_lib")

add_library(${fg_proba_lib_NAME})
target_link_libraries(${fg_proba_lib_NAME} PUBLIC ${fg_lib_NAME})

target_sources(${fg_proba_lib_NAME}
  PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/fg_proba.cpp"

    "${CMAKE_CURRENT_LIST_DIR}/LiteHtmlElement.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/LiteHtmlElement.h"

    "${CMAKE_CURRENT_LIST_DIR}/SkiaCanvasElement.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/SkiaCanvasElement.h"
)


#-----------------------------------------------------------------------
# TODO:
#-----------------------------------------------------------------------

set(fg_proba_NAME "fg_proba")

add_executable(${fg_proba_NAME} ${IOS_MACOSX_BUNDLE} "")
target_link_libraries(${fg_proba_NAME} PRIVATE ${fg_proba_lib_NAME})

if(NOT MINGW AND NOT ANDROID AND NOT IOS
    AND NOT (APPLE AND CMAKE_GENERATOR MATCHES "Unix Makefiles"))
  set_target_properties(${fg_proba_NAME} PROPERTIES
    # Link all libraries into the target so as not to use LD_LIBRARY_PATH.
    LINK_WHAT_YOU_USE ON
  )
endif()


#-----------------------------------------------------------------------
# TODO:
#-----------------------------------------------------------------------

set(fg_proba_test_NAME "fg_proba_test")

add_executable(${fg_proba_test_NAME} ${IOS_MACOSX_BUNDLE} "")
target_link_libraries(${fg_proba_test_NAME} PRIVATE ${fg_proba_lib_NAME} GTest::gtest)

target_sources(${fg_proba_test_NAME}
  PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/fg_proba_test.cpp"
)

if(NOT MINGW AND NOT ANDROID AND NOT IOS
    AND NOT (APPLE AND CMAKE_GENERATOR MATCHES "Unix Makefiles"))
  set_target_properties(${fg_proba_test_NAME} PROPERTIES
    # Link all libraries into the target so as not to use LD_LIBRARY_PATH.
    LINK_WHAT_YOU_USE ON
  )
endif()


#-----------------------------------------------------------------------
# TODO:
#-----------------------------------------------------------------------

if(IOS)
  set(test_BIN_DIR
    "${PROJECT_BINARY_DIR}/test/$<CONFIG>-iphonesimulator/${test_NAME}.app"
  )
elseif((MSVC OR XCODE) AND NOT IOS)
  set(test_BIN_DIR "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>")
else()
  # set(test_BIN_DIR "${CMAKE_CURRENT_BINARY_DIR}")
  set(test_BIN_DIR "$<TARGET_FILE_DIR:${fg_proba_NAME}>")
endif()


#-----------------------------------------------------------------------
# TODO:
#-----------------------------------------------------------------------

set(assets_SRC_DIR "${CMAKE_CURRENT_LIST_DIR}/assets")
set(assets_BIN_DIR "${test_BIN_DIR}/assets")

add_custom_target(prepare_test_assets
  COMMAND
    ${CMAKE_COMMAND} -E make_directory "${assets_BIN_DIR}"

  # Assets
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${assets_SRC_DIR}"
    "${assets_BIN_DIR}"
)

add_dependencies(${fg_proba_NAME}
  prepare_test_assets
)


#-----------------------------------------------------------------------
# TODO:
#-----------------------------------------------------------------------

set(data_SRC_DIR "${CMAKE_CURRENT_LIST_DIR}/test_data")
set(data_BIN_DIR "${test_BIN_DIR}")

# Files in graphics_* differ in some bits.
set(platform_graphics_SRC_DIR "${data_SRC_DIR}/graphics_1")

if("${CMAKE_SYSTEM_NAME}" MATCHES "Linux" AND
    CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  set(platform_graphics_SRC_DIR "${data_SRC_DIR}/graphics_2")
endif()

if(MSVC)
  set(platform_graphics_SRC_DIR "${data_SRC_DIR}/graphics_2")
endif()

if(ANDROID)
  if(NOT skia_use_fixed_gamma_text)
    if(ANDROID_ABI STREQUAL "armeabi-v7a")
      set(platform_graphics_SRC_DIR "${data_SRC_DIR}/graphics_3")
    endif()
    if(ANDROID_ABI STREQUAL "arm64-v8a")
      set(platform_graphics_SRC_DIR "${data_SRC_DIR}/graphics_2")
    endif()
    if(ANDROID_ABI STREQUAL "x86" OR ANDROID_ABI STREQUAL "x86_64")
      set(platform_graphics_SRC_DIR "${data_SRC_DIR}/graphics_1")
    endif()
  endif()
endif()

add_custom_target(prepare_test_data
  COMMAND
    ${CMAKE_COMMAND} -E make_directory "${data_BIN_DIR}"

  # Graphic data
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${platform_graphics_SRC_DIR}/test_output_0.png"
    "${data_BIN_DIR}"
)

add_dependencies(${fg_proba_test_NAME}
  prepare_test_data
)
