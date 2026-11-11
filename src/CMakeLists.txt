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

set(fg_proba_NAME "fg_proba")

add_executable(${fg_proba_NAME} ${IOS_MACOSX_BUNDLE} "")

target_sources(${fg_proba_NAME}
  PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/fg_proba.cpp"
)

if(NOT MINGW AND NOT ANDROID AND NOT IOS
    AND NOT (APPLE AND CMAKE_GENERATOR MATCHES "Unix Makefiles"))
  set_target_properties(${fg_proba_NAME} PROPERTIES
    # Link all libraries into the target so as not to use LD_LIBRARY_PATH.
    LINK_WHAT_YOU_USE ON
  )
endif()

# litehtml
target_link_libraries(${fg_proba_NAME} PRIVATE
  litehtml
)

# RmlUi
target_link_libraries(${fg_proba_NAME} PRIVATE
  RmlUi::RmlUi
)

# Skia
target_link_libraries(${fg_proba_NAME} PRIVATE
  Skia::skshaper Skia::skunicode Skia::skia
)

# Dawn
target_link_libraries(${fg_proba_NAME} PRIVATE
  dawn::webgpu_dawn
)

# SDL3
target_link_libraries(${fg_proba_NAME} PRIVATE
  SDL3::SDL3
)

# POCO
target_link_libraries(${fg_proba_NAME} PRIVATE Poco::Foundation)

# spdlog
target_link_libraries(${fg_proba_NAME} PRIVATE spdlog::spdlog)

# fmt
target_link_libraries(${fg_proba_NAME} PRIVATE fmt::fmt)

# SQLiteCpp
target_link_libraries(${fg_proba_NAME} PRIVATE SQLiteCpp)

# ICU
target_link_libraries(${fg_proba_NAME} PRIVATE
  ICU::io ICU::i18n ICU::uc ICU::data
)

