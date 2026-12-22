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

macro(fg__find_libraries)
  #-----------------------------------------------------------------------
  # Vars
  #-----------------------------------------------------------------------

  if(UNIX AND NOT APPLE AND NOT ANDROID)
    set(system_NAME "linux")
  elseif(APPLE AND NOT IOS)
    set(system_NAME "macos")
  elseif(WIN32)
    set(system_NAME "windows")
  elseif(ANDROID)
    set(system_NAME "android")
  elseif(IOS)
    set(system_NAME "ios")
  endif()

  if(MINGW)
    set(system_NAME "${system_NAME}_MinGW")
  endif()

  set(compiler_NAME "${CMAKE_CXX_COMPILER_ID}_${CMAKE_CXX_COMPILER_VERSION}")
  if(MSVC)
    set(compiler_NAME
      "${compiler_NAME}_${CMAKE_GENERATOR_PLATFORM}_${CMAKE_GENERATOR_TOOLSET}"
    )
  endif()

  set(platform_NAME "${system_NAME}_${compiler_NAME}_${CMAKE_BUILD_TYPE}")

  if(WIN32 OR (UNIX AND NOT APPLE AND NOT ANDROID) OR (APPLE AND NOT IOS))
    set(Skia_PLATFORM ON)
  endif()


  #-----------------------------------------------------------------------
  # Options
  #-----------------------------------------------------------------------

  # if(ANDROID OR IOS)
  #   option(ICU_CROSS_COMPILING "Enable cross compiling" ON)
  # endif()


  #-----------------------------------------------------------------------
  # Unpack, configure, build and find the required libraries
  #-----------------------------------------------------------------------

  # find_package(Threads REQUIRED)  # Used in ICU, ...

  if(BUILD_TESTING)
    enable_testing()
    list(APPEND CMAKE_PREFIX_PATH ${LibCMaker_LIB_DIR}/GoogleTest_LibCMaker/cmake)
    find_package(GTest REQUIRED CONFIG)
    # list(PREPEND fg_link_libraries GTest::gtest_main)
    # list(PREPEND fg_link_libraries GTest::gtest)
  endif()

  list(APPEND CMAKE_PREFIX_PATH ${LibCMaker_LIB_DIR}/ghc_filesystem_LibCMaker/cmake)
  find_package(ghc_filesystem REQUIRED CONFIG)
  list(PREPEND fg_link_libraries ghcFilesystem::ghc_filesystem)

  list(APPEND CMAKE_PREFIX_PATH ${LibCMaker_LIB_DIR}/ICU_LibCMaker/cmake)
  find_package(ICU REQUIRED CONFIG)
  list(PREPEND fg_link_libraries ICU::io ICU::i18n ICU::uc ICU::data)

  list(APPEND CMAKE_PREFIX_PATH ${LibCMaker_LIB_DIR}/SQLiteCpp_LibCMaker/cmake)
  find_package(SQLiteCpp REQUIRED CONFIG)
  list(PREPEND fg_link_libraries SQLiteCpp)

  list(APPEND CMAKE_PREFIX_PATH ${LibCMaker_LIB_DIR}/fmt_LibCMaker/cmake)
  find_package(fmt REQUIRED CONFIG)
  list(PREPEND fg_link_libraries fmt::fmt)

  list(APPEND CMAKE_PREFIX_PATH ${LibCMaker_LIB_DIR}/spdlog_LibCMaker/cmake)
  find_package(spdlog REQUIRED CONFIG)
  list(PREPEND fg_link_libraries spdlog::spdlog)

  list(APPEND CMAKE_PREFIX_PATH ${LibCMaker_LIB_DIR}/POCO_LibCMaker/cmake)
  find_package(Poco REQUIRED COMPONENTS Foundation CONFIG)
  list(PREPEND fg_link_libraries Poco::Foundation)

  list(APPEND CMAKE_PREFIX_PATH ${LibCMaker_LIB_DIR}/SDL3_LibCMaker/cmake)
  find_package(SDL3 REQUIRED CONFIG)
  list(PREPEND fg_link_libraries SDL3::SDL3)

  list(APPEND CMAKE_PREFIX_PATH ${LibCMaker_LIB_DIR}/Dawn_LibCMaker/cmake)
  find_package(Dawn REQUIRED CONFIG)
  list(PREPEND fg_link_libraries dawn::webgpu_dawn)

  list(APPEND CMAKE_PREFIX_PATH ${LibCMaker_LIB_DIR}/Skia_LibCMaker/cmake)
  find_package(Skia REQUIRED CONFIG)
  list(PREPEND fg_link_libraries Skia::skshaper Skia::skunicode Skia::skia)
  # list(PREPEND fg_link_libraries Skia::svg)

  list(APPEND CMAKE_PREFIX_PATH ${LibCMaker_LIB_DIR}/RmlUi_LibCMaker/cmake)
  find_package(RmlUi REQUIRED CONFIG)
  list(PREPEND fg_link_libraries RmlUi::RmlUi)

  list(APPEND CMAKE_PREFIX_PATH ${LibCMaker_LIB_DIR}/litehtml_LibCMaker/cmake)
  find_package(litehtml REQUIRED CONFIG)
  list(PREPEND fg_link_libraries litehtml)

  # For the convenience of development, for install all deps libraries.
  if(FALSE)
  # if(TRUE)
    add_subdirectory(${PROJECT_SOURCE_DIR}/src/dummy)
    return()
  endif()



  #if(USE_BOOST_LIB OR ANDROID OR APPLE)
  #  # TODO: Android std::filesystem support:
  #  # https://developer.android.com/ndk/downloads/revision_history
  #  # Android NDK, Revision r22:
  #  # std::filesystem support is now included. There are two known issues:
  #  #    Issue 1258: std::filesystem::perm_options::nofollow may not be honored on old devices.
  #  #    Issue 1260: std::filesystem::canonical will incorrectly succeed when passed a non-existent path on old devices.
  #  # Also see:
  #  # https://github.com/android/ndk/issues/609
  #  # https://android.googlesource.com/platform/ndk/+/master/docs/Roadmap.md#c_file-system-api
  #  #
  #  # TODO: Apple std::filesystem support:
  #  # Only for iOS 13+, macOS 10.15+, watchOS 6+, tvOS 13+ with Xcode 11 or Clang 9
  #  # https://developer.apple.com/documentation/xcode_release_notes/xcode_11_release_notes
  #  # "Clang now supports the C++17 <filesystem> library for iOS 13, macOS 10.15, watchOS 6, and tvOS 13."
  #
  #  set(USE_BOOST ON)  # TODO: rename to USE_BOOST_FILESYSTEM
  #  set(BOOST_lib_COMPONENTS
  #    filesystem system
  #    CACHE STRING "BOOST_lib_COMPONENTS"
  #  )
  #  include(${LibCMaker_LIB_DIR}/LibCMaker_Boost/cmr_build_boost.cmake)  # 10:00
  #endif()
endmacro()
