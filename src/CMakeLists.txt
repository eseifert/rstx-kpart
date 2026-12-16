# SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>
# SPDX-License-Identifier: LGPL-2.1-or-later

add_definitions(-DTRANSLATION_DOMAIN=\"rstxpart\")

# The only code that uses rstx; rstx.hpp reports failures with exceptions.
add_library(rstxrenderer STATIC
    rstxrenderer.cpp
    rstxrenderer.h
)
set_target_properties(rstxrenderer PROPERTIES POSITION_INDEPENDENT_CODE ON)
kde_target_enable_exceptions(rstxrenderer PRIVATE)
target_include_directories(rstxrenderer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(rstxrenderer
    PUBLIC
        Qt6::Core
    PRIVATE
        rstx::rstx
)
