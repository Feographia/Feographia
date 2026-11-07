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

macro(fg__compilers_warnings)

  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(
      -Werror

      # Basic mandatory sets
      -Wall
      -Wextra
      -Wpedantic
      -pedantic-errors

      # NOTE: -Weffc++: be aware that the standard library headers
      # do not obey all of these guidelines.
      -Weffc++

      # Control of type conversion and precision
      -Wconversion
      -Wdouble-promotion
      -Wsign-conversion

      # Memory, pointer, and type-casting safety
      -Walloca
      -Wcast-align=strict
      -Wcast-qual
      -Wnull-dereference
      -Wuseless-cast
      -Wvla
      -Wzero-as-null-pointer-constant

      # Code logic, scopes, and quality
      -Wdate-time
      -Wduplicated-branches
      -Wduplicated-cond
      -Wformat-signedness
      -Wformat=2
      -Wlogical-op
      -Wmissing-declarations
      -Wshadow
      -Wtrampolines
      -Wundef

      # Real benefit for C++
      -Walloc-zero
      -Wbidi-chars=any,ucn
      -Wcatch-value=3
      -Wconditionally-supported
      -Wdeprecated-copy-dtor
      -Wextra-semi
      -Wformat-overflow=2
      -Wformat-truncation=2
      -Winvalid-pch
      -Wmissing-include-dirs
      -Wnon-virtual-dtor
      -Wold-style-cast
      -Woverloaded-virtual
      -Wplacement-new=2
      -Wredundant-decls
      -Wsign-promo
      -Wsuggest-override

      # Enable as the situation requires
      -Wleading-whitespace=spaces
      -Wtrailing-whitespace=any
      -Wkeyword-macro

      # -Wno-*
      # -Wno-unknown-pragmas
    )
  endif()

  if(CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang"
       OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    add_compile_options(
      -Werror

      # Basic mandatory sets
      -Wall
      -Wextra
      -Wpedantic
      -pedantic-errors

      # Control of types, conversions, and precision
      -Wbitfield-enum-conversion
      -Wconversion
      -Wdouble-promotion
      -Wsign-conversion

      # Modern C++, OOP, and Class Architecture
      -Wctad-maybe-unsupported
      -Wdeprecated-copy-with-dtor
      -Wnon-virtual-dtor
      -Wnrvo
      -Wold-style-cast
      -Wsuggest-destructor-override
      -Wsuggest-override
      -Wunique-object-duplication
      -Wweak-vtables
      -Wzero-as-null-pointer-constant

      # Scopes, shadowing, and modularity
      -Wheader-hygiene
      -Wmissing-variable-declarations
      -Wshadow-all
      -Wunneeded-internal-declaration
      -Wunneeded-member-function
      -Wunused-exception-parameter

      # Logic, memory, and security
      -Walloca
      -Wcast-align
      -Wcast-qual
      -Wcomma
      -Wconditional-uninitialized
      -Wdate-time
      -Wformat-signedness
      -Wformat=2
      -Wimplicit-fallthrough
      -Wloop-analysis
      -Wundef

      # Unique Clang analysis umbrellas (to be enabled as required by the task)
      -Wdocumentation
      -Wlifetime-safety
      -Wthread-safety

      # Real benefit for C++
      -Warray-bounds-pointer-arithmetic
      -Wassign-enum
      -Wduplicate-enum
      -Wextra-semi-stmt
      -Wformat-pedantic
      -Widiomatic-parentheses
      -Wmissing-noreturn
      -Wnonportable-system-include-path
      -Wover-aligned
      -Wredundant-parens
      -Wshift-sign-overflow
      -Wundefined-func-template
      -Wundefined-reinterpret-cast
      -Wunreachable-code-aggressive
      -Wunused-template
      -Wused-but-marked-unused
      -Wvector-conversion

      # Useful only for specific tasks
      # -Wdocumentation-pedantic
      # -Wfloat-equal
      # -Wsigned-enum-bitfield
      # -Wtautological-overlap-compare
      # -Wunused-macros

      # -Wno-*
      # -Wno-unknown-pragmas
      # -Wno-unknown-warning-option
    )
  endif()

  if(MSVC)
    add_compile_options(
      -WX #  Treats all compiler warnings as errors
      -W4 #  displays level 1, level 2, and level 3 warnings, and all level 4 (informational) warnings that aren't off by default
      -permissive- #  Standards conformance
      -analyze # (Code analysis)  Enables code analysis and control options

      -external:anglebrackets  # Treats all headers included by #include <header>, where the header file is enclosed in angle brackets (< >), as external headers
      -external:W0  # This option sets the default warning level to n (a value from 0 to 4) for external headers, -external:W0 effectively turns off warnings for external headers

      # Memory, type, and conversion safety
      -w14165 # (level 1)  'HRESULT' is being converted to 'bool'; are you sure this is what you want?
      -w14242 # (level 4)  'identifier': conversion from 'type1' to 'type2', possible loss of data
      -w14254 # (level 4)  'operator': conversion from 'type1' to 'type2', possible loss of data
      -w14265 # (level 3)  'class': class has virtual functions, but destructor is not virtual
      -w14287 # (level 3)  'operator': unsigned/negative constant mismatch
      -w14296 # (level 4)  'operator': expression is always false
      -w14365 # (level 4)  'action': conversion from 'type_1' to 'type_2', signed/unsigned mismatch
      -w14800 # (level 4)  Implicit conversion from 'type' to bool. Possible information loss 16.0
      -w14826 # (level 2)  Conversion from 'type1' to 'type2' is sign-extended. This may cause unexpected runtime behavior.
      -w14905 # (level 1)  wide string literal cast to 'LPSTR'
      -w14906 # (level 1)  string literal cast to 'LPWSTR'
      -w14928 # (level 1)  illegal copy-initialization; more than one user-defined conversion has been implicitly applied
      -w14946 # (level 1)  reinterpret_cast used between related classes: 'class1' and 'class2'

      # Logical errors and flow control
      -w14061 # (level 4)  enumerator 'identifier' in a switch of enum 'enumeration' is not explicitly handled by a case label
      -w14062 # (level 4)  enumerator 'identifier' in a switch of enum 'enumeration' is not handled
      -w14545 # (level 1)  expression before comma evaluates to a function which is missing an argument list
      -w14546 # (level 1)  function call before comma missing argument list
      -w14547 # (level 1)  'operator': operator before comma has no effect; expected operator with side-effect
      -w14549 # (level 1)  'operator1': operator before comma has no effect; did you intend 'operator2'?
      -w14555 # (level 1)  expression has no effect; expected expression with side-effect
      -w14574 # (level 4)  'identifier' is defined to be '0': did you mean to use '#if identifier'?
      -w14702 # (level 4)  unreachable code
      -w14715 # (level 1)  'function': not all control paths return a value

      # Architecture, OOP, and Modern C++
      -w14263 # (level 4)  'function': member function does not override any base class virtual member function
      -w14264 # (level 1)  'virtual_function': no override available for virtual member function from base 'class'; function is hidden
      -w14266 # (level 4)  'function': no override available for virtual member function from base 'type'; function is hidden
      -w14355 #            'this' : used in base member initializer list
      -w14582 # (level 4)  'type': constructor is not implicitly called
      -w14583 # (level 4)  'type': destructor is not implicitly called
      -w14608 # (level 3)  'union_member' has already been initialized by another union member in the initializer list, 'union_member' Perm
      -w14640 # (level 3)  'instance': construction of local static object is not thread-safe
      -w14643 # (level 4)  Forward declaring 'identifier' in namespace std is not permitted by the C++ Standard. 15.8
      -w14868 # (level 4)  'file(line_number)' compiler may not enforce left-to-right evaluation order in braced initialization list
      -w15038 # (level 4)  data member 'member1' will be initialized after data member 'member2' 15.3
      -w15039 # (level 4)  'function': pointer or reference to potentially throwing function passed to extern C function under -EHc. Undefined behavior may occur if this function throws an exception. 15.5
      -w15262 # (level 1)  implicit fall-through occurs here; are you missing a break statement? Use [[fallthrough]] when a break statement is intentionally omitted between cases

      # Build, macros, and hygiene
      -w14577 # (level 1)  'noexcept' used with no exception handling mode specified; termination on exception is not guaranteed. Specify /EHsc
      -w14598 # (level 1 and level 3)  '#include "header"': header number header-number in the precompiled header does not match current compilation at that position 14.3
      -w14599 # (level 3)  'option path': command-line argument number number does not match pre-compiled header 14.3
      -w14600 # (level 1)  #pragma 'macro name' : expected a valid non-empty string
      -w14602 # (level 1)  #pragma pop_macro : 'macro name' no previous #pragma push_macro for this identifier
      -w14603 # (level 1)  '<identifier>' : macro is not defined or definition is different after precompiled header use
      -w14604 # (level 1)  'type': passing an argument of this type by value across the native/managed boundary requires the type to be move- or copy-constructible. Otherwise, the runtime behavior is undefined
      -w14605 # (level 1)  '/Dmacro' specified on current command line, but was not specified when precompiled header was built
      -w14619 # (level 3)  #pragma warning: there is no warning number 'number'
      -w14654 # (level 4)  Code placed before include of precompiled header line will be ignored. Add code to precompiled header. 14.1
      -w14777 # (level 4)  'function' : format string 'string' requires an argument of type 'type1', but variadic argument number has type 'type2'
      -w15031 # (level 4)  #pragma warning(pop): likely mismatch, popping warning state pushed in different file 14.1
      -w15032 # (level 4)  detected #pragma warning(push) with no corresponding #pragma warning(pop) 14.1

      # Hidden bugs and dangerous constructs
      -w14426 # (level 1)  optimization flags changed after including header, may be due to #pragma optimize() 14.1
      -w14435 # (level 4)  'class1' : Object layout under /vd2 will change due to virtual base 'class2'
      -w14437 # (level 4)  dynamic_cast from virtual base 'class1' to 'class2' could fail in some contexts
      -w14557 # (level 3)  '__assume' contains effect 'effect'
      -w14749 # (level 4)  conditionally supported: offsetof applied to non-standard-layout type 'type'
      -w14767 # (level 4)  section name 'symbol' is longer than 8 characters and will be truncated by the linker
      -w14768 # (level 3)  __declspec attributes before linkage specification are ignored
      -w14841 # (level 4)  non-standard extension used: compound member designator used in offsetof
      -w14842 # (level 4)  the result of 'offsetof' applied to a type using multiple inheritance is not guaranteed to be consistent between compiler releases
      -w15022 #            'type': multiple move constructors specified
      -w15023 #            'type': multiple move assignment operators specified

      ## System headers
      # -w14548 # (level 1)  expression before comma has no effect; expected expression with side-effect
      # -w14774 # (level 4)  'string' : format string expected in argument number is not a string literal
      ## GTest
      # -w14668 # (level 4)  'symbol' is not defined as a preprocessor macro, replacing with '0' for 'directives'

      # Depends on the situation (varies by codebase)
      -w14471 # (level 4)  a forward declaration of an unscoped enumeration must have an underlying type (int assumed) Perm
      -w14746 #            volatile access of 'expression' is subject to /volatile:<iso|ms> setting; consider using __iso_volatile_load/store intrinsic functions
      -w14822 # (level 1)  'member': local class member function does not have a body

      ## Suppress warnings.
      # -wd4068 # (level 1) unknown pragma
    )
  endif()

endmacro()
