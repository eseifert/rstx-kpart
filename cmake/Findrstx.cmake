# SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>
# SPDX-License-Identifier: LGPL-2.1-or-later

#[=======================================================================[.rst:
Findrstx
--------

Finds rstx's C library (librstx) and its headers ``rstx.h`` and
``rstx.hpp``, through the ``rstx.pc`` file that rstx's build (cargo-c)
installs.

Defines ``rstx_FOUND``, ``rstx_VERSION``, ``rstx_LIBRARIES`` and
``rstx_INCLUDE_DIRS``, and the imported target ``rstx::rstx``.
#]=======================================================================]

find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(PC_rstx QUIET rstx)
endif()

find_library(rstx_LIBRARIES
    NAMES rstx
    HINTS ${PC_rstx_LIBRARY_DIRS}
)
find_path(rstx_INCLUDE_DIRS
    NAMES rstx.hpp
    HINTS ${PC_rstx_INCLUDE_DIRS}
)

# The version is only in rstx.pc, not in the headers.
set(rstx_VERSION ${PC_rstx_VERSION})

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(rstx
    REQUIRED_VARS
        rstx_LIBRARIES
        rstx_INCLUDE_DIRS
    VERSION_VAR
        rstx_VERSION
)

if(rstx_FOUND AND NOT TARGET rstx::rstx)
    add_library(rstx::rstx UNKNOWN IMPORTED)
    set_target_properties(rstx::rstx PROPERTIES
        IMPORTED_LOCATION "${rstx_LIBRARIES}"
        INTERFACE_INCLUDE_DIRECTORIES "${rstx_INCLUDE_DIRS}"
    )
endif()

mark_as_advanced(rstx_LIBRARIES rstx_INCLUDE_DIRS)

include(FeatureSummary)
set_package_properties(rstx PROPERTIES
    DESCRIPTION "A fast, safe reStructuredText parser and converter"
    URL "https://github.com/eseifert/rstx"
)
