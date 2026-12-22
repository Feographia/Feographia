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

set(prj_options "${CMAKE_CURRENT_LIST_DIR}/.prj_options.cmake")
if(EXISTS ${prj_options})
  include(${prj_options})
endif()

set(Fg_CMake_DIR "${CMAKE_CURRENT_LIST_DIR}/cmake")
set(LibCMaker_LIB_DIR "${CMAKE_CURRENT_LIST_DIR}/libs/LibCMaker_Libs")
set(LibCMaker_DIR "${CMAKE_CURRENT_LIST_DIR}/libs/LibCMaker")

include("${LibCMaker_DIR}/cmake/cmr_get_cmake_min_ver.cmake" NO_POLICY_SCOPE)
cmr_get_cmake_min_ver()
cmake_minimum_required(VERSION ${cmr_CMAKE_MIN_VER})

include(CMakeDependentOption)
include("${LibCMaker_DIR}/cmake/cmr_functions.cmake")
include("${Fg_CMake_DIR}/fg_functions.cmake")
include("${Fg_CMake_DIR}/fg__macros.cmake")
include("${Fg_CMake_DIR}/fg__compilers_flags.cmake")
include("${Fg_CMake_DIR}/fg__find_libraries.cmake")
include("${Fg_CMake_DIR}/fg__compilers_warnings.cmake")


#-----------------------------------------------------------------------
# Feographia project
#-----------------------------------------------------------------------

fg__before_project()

# # If LTO is used, all these languages must be enabled.
# project(Feographia CXX C ASM)
project(Feographia CXX)


#-----------------------------------------------------------------------
# Options
#-----------------------------------------------------------------------

option(cmr_BUILD_MULTIPROC "cmr_BUILD_MULTIPROC" ON)

option(BUILD_SHARED_LIBS "BUILD_SHARED_LIBS" OFF)
option(BUILD_TESTING "Build the testing tree." OFF)
option(CMAKE_VERBOSE_MAKEFILE "CMAKE_VERBOSE_MAKEFILE" OFF)

option(IOS_DISABLE_CODESIGN "IOS_DISABLE_CODESIGN" ON)

cmake_dependent_option(cmr_USE_STATIC_RUNTIME
  "cmr_USE_STATIC_RUNTIME"
  ON BUILD_SHARED_LIBS OFF
)

# NOTE: Turn OFF ccache if there are problems with linking and LTO.
include(CheckIPOSupported)
check_ipo_supported(RESULT is_ipo_supported)
cmake_dependent_option(CMAKE_INTERPROCEDURAL_OPTIMIZATION
  "CMAKE_INTERPROCEDURAL_OPTIMIZATION"
  OFF is_ipo_supported OFF
)


#-----------------------------------------------------------------------
# TODO:
#-----------------------------------------------------------------------

include(GNUInstallDirs)

fg__project_settings()
fg__compilers_flags()
fg_print_system_info()
fg__find_libraries()
fg__compilers_warnings()

# TODO: Use litehtml for viewing of dictionaries and other HTML texts.
#include(htmlgrapheas)  # TODO: to fg_macros.cmake or fg_functions.cmake


#-----------------------------------------------------------------------
# Feographia sources
#-----------------------------------------------------------------------

add_subdirectory(
  "${CMAKE_CURRENT_LIST_DIR}/src"
  "${PROJECT_BINARY_DIR}/Feographia"
)

add_subdirectory(
  "${CMAKE_CURRENT_LIST_DIR}/src/proba"
)

add_subdirectory(test)
