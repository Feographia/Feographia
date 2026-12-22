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

set(fg_lib_NAME "fg_lib")
set(fg_lib_NAME ${fg_lib_NAME} PARENT_SCOPE)

add_library(${fg_lib_NAME})

target_sources(${fg_lib_NAME}
  PUBLIC
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/FgFontEngine/FallbackFontRunIterator.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/FgFontEngine/FallbackFontRunIterator.h"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/FgFontEngine/FontFace.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/FgFontEngine/FontFace.h"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/FgFontEngine/FontFaceHandleDefault.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/FgFontEngine/FontFaceHandleDefault.h"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/FgFontEngine/FontFaceLayer.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/FgFontEngine/FontFaceLayer.h"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/FgFontEngine/FontFamily.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/FgFontEngine/FontFamily.h"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/FgFontEngine/FontProvider.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/FgFontEngine/FontProvider.h"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/FgFontEngine/FontTypes.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/FgFontEngine/FontTypes.h"

    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/LiteHtmlDocumentContainer.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/LiteHtmlDocumentContainer.h"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/RmlUiFontEngineInterface.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/RmlUiFontEngineInterface.h"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/RmlUiRenderInterface.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/RmlUiRenderInterface.h"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/RmlUiSystemInterface.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/Fg/PlatformLayer/RmlUiSystemInterface.h"
)

target_include_directories(${fg_lib_NAME} INTERFACE "${CMAKE_CURRENT_LIST_DIR}")
target_link_libraries(${fg_lib_NAME} PUBLIC ${fg_link_libraries})
