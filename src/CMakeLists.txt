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


#-----------------------------------------------------------------------
# TODO: Remove it.
#-----------------------------------------------------------------------

return()


#-----------------------------------------------------------------------
# TODO:
#-----------------------------------------------------------------------

if(BUILD_TESTING)
  set(fg_proba_test_NAME "fg_proba_test")

  add_executable(${fg_proba_test_NAME} ${IOS_MACOSX_BUNDLE} "")

  target_sources(${fg_proba_test_NAME}
    PRIVATE
      "${CMAKE_CURRENT_LIST_DIR}/fg_proba_test.cpp"
      # TODO: remove it.
      "${CMAKE_CURRENT_LIST_DIR}/FileUtil.cpp"
  )

  if(NOT MINGW AND NOT ANDROID AND NOT IOS
      AND NOT (APPLE AND CMAKE_GENERATOR MATCHES "Unix Makefiles"))
    set_target_properties(${fg_proba_test_NAME} PROPERTIES
      # Link all libraries into the target so as not to use LD_LIBRARY_PATH.
      LINK_WHAT_YOU_USE ON
    )
  endif()

  add_test(NAME ${fg_proba_test_NAME} COMMAND ${fg_proba_test_NAME})
  set_tests_properties(${fg_proba_test_NAME} PROPERTIES
    PASS_REGULAR_EXPRESSION "\\[  PASSED  \\]"
  )
  set_tests_properties(${fg_proba_test_NAME} PROPERTIES
    FAIL_REGULAR_EXPRESSION "\\[  FAILED  \\]"
  )

  # GTest
  target_link_libraries(${fg_proba_test_NAME} PRIVATE
    GTest::gtest_main
  )

  # litehtml
  target_link_libraries(${fg_proba_test_NAME} PRIVATE
    litehtml
  )

  # RmlUi
  target_link_libraries(${fg_proba_test_NAME} PRIVATE
    RmlUi::RmlUi
  )

  # Skia
  target_link_libraries(${fg_proba_test_NAME} PRIVATE
    Skia::skshaper Skia::skunicode Skia::skia
  )

  # Dawn
  target_link_libraries(${fg_proba_test_NAME} PRIVATE
    dawn::webgpu_dawn
  )

  # SDL3
  target_link_libraries(${fg_proba_test_NAME} PRIVATE
    SDL3::SDL3
  )

  # POCO
  target_link_libraries(${fg_proba_test_NAME} PRIVATE Poco::Foundation)

  # spdlog
  target_link_libraries(${fg_proba_test_NAME} PRIVATE spdlog::spdlog)

  # fmt
  target_link_libraries(${fg_proba_test_NAME} PRIVATE fmt::fmt)

  # SQLiteCpp
  target_link_libraries(${fg_proba_test_NAME} PRIVATE SQLiteCpp)

  # ICU
  target_link_libraries(${fg_proba_test_NAME} PRIVATE
    ICU::io ICU::i18n ICU::uc ICU::data
  )
endif()


#-----------------------------------------------------------------------
# TODO: Remove it.
#-----------------------------------------------------------------------

return()


#-----------------------------------------------------------------------
# TODO:
#-----------------------------------------------------------------------

set(fgkardia_TARGET "feographia_kardia")

include(GNUInstallDirs)


#-----------------------------------------------------------------------
# Set vars to Feographia
#-----------------------------------------------------------------------

if(NOT FT_WITH_HARFBUZZ)
  message(FATAL_ERROR
    "Please set FT_WITH_HARFBUZZ=ON and build FreeType with HarfBuzz."
  )
endif()


#-----------------------------------------------------------------------
# Feographia
#-----------------------------------------------------------------------

set(private_src_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(interface_src_DIR "${CMAKE_INSTALL_INCLUDEDIR}")
set(build_src_DIR
  "$<BUILD_INTERFACE:${private_src_DIR}>"
)
set(install_src_DIR
  "$<INSTALL_INTERFACE:${interface_src_DIR}>"
)
set(public_src_DIR "${build_src_DIR}${install_src_DIR}")

add_library(${fgkardia_TARGET} "")
set_target_properties(${fgkardia_TARGET} PROPERTIES
  CXX_STANDARD 17
)
set_target_properties(${fgkardia_TARGET} PROPERTIES
  CXX_STANDARD_REQUIRED ON
)
if(NOT MINGW AND NOT ANDROID AND NOT IOS
    AND NOT (APPLE AND CMAKE_GENERATOR MATCHES "Unix Makefiles"))
  set_target_properties(${fgkardia_TARGET} PROPERTIES
    # Link all libraries into the target so as not to use LD_LIBRARY_PATH.
    LINK_WHAT_YOU_USE ON
  )
endif()

if(MSVC AND BUILD_SHARED_LIBS)
    set_target_properties(${fgkardia_TARGET} PROPERTIES
        WINDOWS_EXPORT_ALL_SYMBOLS ON
    )
endif()

# Export Feographia's include dirs.
target_include_directories(${fgkardia_TARGET} PUBLIC ${public_src_DIR})

target_sources(${fgkardia_TARGET}
  PRIVATE
#    ${private_src_DIR}/Fg/Module/Bible/Base/Deque.cpp
#    ${private_src_DIR}/Fg/Module/Bible/Base/Fragment.cpp
#    ${private_src_DIR}/Fg/Module/Bible/Base/View.cpp

#    ${private_src_DIR}/Fg/Module/Bible/Block/Block.cpp
#    ${private_src_DIR}/Fg/Module/Bible/Block/BlockDeque.cpp
#    ${private_src_DIR}/Fg/Module/Bible/Block/BlockView.cpp

#    ${private_src_DIR}/Fg/Module/Bible/Text/WordDeque.cpp
#    ${private_src_DIR}/Fg/Module/Bible/Text/WordView.cpp
#    ${private_src_DIR}/Fg/Module/Bible/Text/WordPartView.cpp

    ${private_src_DIR}/Fg/Module/Bible/Text/Text.cpp
    ${private_src_DIR}/Fg/Module/Bible/Text/TextCreateTable.sql
    ${private_src_DIR}/Fg/Module/Bible/Text/TextInsertWords.sql
    ${private_src_DIR}/Fg/Module/Bible/Text/TextSelectWords.sql

    # ${private_src_DIR}/Fg/Renderer/Cairo.cpp

    # ${private_src_DIR}/Fg/Renderer/Font/Case.cpp
    # ${private_src_DIR}/Fg/Renderer/Font/Font.cpp

    ${private_src_DIR}/Fg/Util/FileUtil.cpp

    # ${private_src_DIR}/Fg/Renderer/litehtml/LiteHtmlContainer.cpp
    # ${private_src_DIR}/Fg/Renderer/litehtml/LiteHtmlRenderer.cpp

  PUBLIC
    ${public_src_DIR}/Fg/Shared/Types.h

#    ${public_src_DIR}/Fg/Module/Bible/Base/Deque.h
#    ${public_src_DIR}/Fg/Module/Bible/Base/Fragment.h
#    ${public_src_DIR}/Fg/Module/Bible/Base/View.h

#    ${public_src_DIR}/Fg/Module/Bible/Block/Block.h
#    ${public_src_DIR}/Fg/Module/Bible/Block/BlockDeque.h
#    ${public_src_DIR}/Fg/Module/Bible/Block/BlockView.h

#    ${public_src_DIR}/Fg/Module/Bible/Text/WordDeque.h
#    ${public_src_DIR}/Fg/Module/Bible/Text/WordView.h
#    ${public_src_DIR}/Fg/Module/Bible/Text/WordPartView.h

    ${public_src_DIR}/Fg/Module/Bible/Text/Text.h

    # ${public_src_DIR}/Fg/Renderer/Cairo.h

    # ${public_src_DIR}/Fg/Renderer/Font/Case.h
    # ${public_src_DIR}/Fg/Renderer/Font/Font.h
    ${public_src_DIR}/Fg/Renderer/Font/Types.h

    ${public_src_DIR}/Fg/Util/FileUtil.h
#    ${public_src_DIR}/Fg/Util/Filesystem.h
    ${public_src_DIR}/Fg/Util/StringUtil.h

    # ${public_src_DIR}/Fg/Renderer/litehtml/LiteHtmlContainer.h
    # ${public_src_DIR}/Fg/Renderer/litehtml/LiteHtmlRenderer.h
)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  set_source_files_properties(
    ${private_src_DIR}/Fg/Module/Bible/Text/Text.cpp
    PROPERTIES COMPILE_OPTIONS
    "-Wno-noexcept"
  )
endif()


#-----------------------------------------------------------------------
# Link to the libraries
#-----------------------------------------------------------------------

# litehtml, gumbo (embedded into litehtml)
#target_link_libraries(${fgkardia_TARGET} PRIVATE litehtml::litehtml)

# Cairo
#target_link_libraries(${fgkardia_TARGET} PRIVATE Cairo::Cairo)

# Pixman
#target_link_libraries(${fgkardia_TARGET} PRIVATE Pixman::Pixman)

# FontConfig
#target_link_libraries(${fgkardia_TARGET} PRIVATE Fontconfig::Fontconfig)

# FreeType
#target_link_libraries(${fgkardia_TARGET} PRIVATE Freetype::Freetype)

# HarfBuzz
#target_include_directories(${fgkardia_TARGET} PRIVATE ${HARFBUZZ_INCLUDE_DIR})
# From <freetype sources>/docs/CHANGES:
#  Note that HarfBuzz depends on FreeType.
#target_link_libraries(${fgkardia_TARGET} PRIVATE
#  ${HARFBUZZ_LIBRARY} Freetype::Freetype
#)

#if(USE_BOOST)
#  target_compile_definitions(${fgkardia_TARGET} PRIVATE USE_BOOST)
#
#  # Boost
#  target_link_libraries(${fgkardia_TARGET} PRIVATE
#    Boost::disable_autolinking Boost::filesystem Boost::system
#  )
#endif()

# POCO
target_link_libraries(${fgkardia_TARGET} PRIVATE Poco::Foundation)

# SQLiteModernCPP
target_include_directories(
  ${fgkardia_TARGET} PRIVATE ${SQLITEMODERNCPP_INCLUDE_DIR}
)

# SQLite3
target_link_libraries(${fgkardia_TARGET} PRIVATE sqlite3)

# RmlUi
target_link_libraries(${fgkardia_TARGET} PUBLIC RmlUi::RmlUi)

# Skia
target_link_libraries(${fgkardia_TARGET} PUBLIC
  Skia::skottie
  Skia::sksg
  Skia::skparagraph
  Skia::sktext
  Skia::particles
  Skia::skshaper Skia::skunicode Skia::skia

  # Skia::skshaper Skia::skunicode Skia::skia
)

# ICU
#if(NOT BUILD_SHARED_LIBS)
#  target_compile_definitions(${fgkardia_TARGET} PRIVATE U_STATIC_IMPLEMENTATION)
#endif()
#target_link_libraries(${fgkardia_TARGET} PRIVATE ICU::i18n ICU::uc ICU::data)
# ICU is embedded in Skia.
target_link_libraries(${fgkardia_TARGET} PRIVATE ICU::ICU)
target_compile_definitions(${fgkardia_TARGET} PRIVATE
  UNISTR_FROM_CHAR_EXPLICIT=explicit
  UNISTR_FROM_STRING_EXPLICIT=explicit
)

# Expat
#target_include_directories(${fgkardia_TARGET} PRIVATE ${EXPAT_INCLUDE_DIR})
#target_link_libraries(${fgkardia_TARGET} PRIVATE ${EXPAT_LIBRARY})

# STLCache
#target_include_directories(${fgkardia_TARGET} PRIVATE ${STLCACHE_INCLUDE_DIR})

# spdlog
target_link_libraries(${fgkardia_TARGET} PRIVATE spdlog::spdlog)

# fmt
target_link_libraries(${fgkardia_TARGET} PRIVATE fmt::fmt)

# libpng
#target_link_libraries(${fgkardia_TARGET} PRIVATE PNG::PNG)

# zlib
#target_link_libraries(${fgkardia_TARGET} PRIVATE ZLIB::ZLIB)  # icluded in PNG::PNG

#if(MSVC)
#  # Dirent
#  target_include_directories(${fgkardia_TARGET} PRIVATE ${DIRENT_INCLUDE_DIR})
#endif()

# Threads, pthread
if(CMAKE_USE_PTHREADS_INIT)
  target_link_libraries(${fgkardia_TARGET} PRIVATE Threads::Threads)
endif()

# android_support
if(ANDROID AND ANDROID_NATIVE_API_LEVEL LESS 21)
  target_link_libraries(${fgkardia_TARGET} PRIVATE android_support)
endif()


#-----------------------------------------------------------------------
# Platforms
#-----------------------------------------------------------------------

#-----------------------------------------------------------------------
# wxWidgets
#-----------------------------------------------------------------------

# To run the application on Linux with the shared libs which are installed
# to the non standard path specified in CMAKE_INSTALL_PREFIX use:
# LD_LIBRARY_PATH="<${CMAKE_INSTALL_PREFIX}>/lib:.:$LD_LIBRARY_PATH" ./html_grapheas
# where <${CMAKE_INSTALL_PREFIX}> is path which is used
# as value for CMAKE_INSTALL_PREFIX.

if(wxWidgets_PLATFORM)
  # FeographiaAppWx
  set(FgAppWx_DIR ${CMAKE_CURRENT_LIST_DIR}/Fg/Platform/wxwidgets)
#  add_subdirectory("${FgAppWx_DIR}" "${PROJECT_BINARY_DIR}/FeographiaAppWx")
endif()

if(Skia_PLATFORM)
  # FeographiaAppSkia
  set(FgAppSkia_DIR ${CMAKE_CURRENT_LIST_DIR}/Fg/Platform/Skia)
  add_subdirectory("${FgAppSkia_DIR}" "${PROJECT_BINARY_DIR}/FeographiaAppSkia")
endif()
