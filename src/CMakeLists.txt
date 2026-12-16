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

configure_file(rstxpart.json.in ${CMAKE_CURRENT_BINARY_DIR}/rstxpart.json @ONLY)

add_library(rstxpart MODULE
    rstxbrowserextension.cpp
    rstxbrowserextension.h
    rstxdocument.cpp
    rstxdocument.h
    rstxfindbar.cpp
    rstxfindbar.h
    rstxpart.cpp
    rstxpart.h
    rstxpartfactory.cpp
    rstxpartfactory.h
    rstxstylesheet.cpp
    rstxstylesheet.h
    rstxview.cpp
    rstxview.h

    rstxpart.qrc
)
target_link_libraries(rstxpart
    rstxrenderer
    KF6::ColorScheme
    KF6::I18n
    KF6::KIOCore
    KF6::Parts
    KF6::SyntaxHighlighting
    KF6::WidgetsAddons
    Qt6::Widgets
)

install(TARGETS rstxpart DESTINATION ${KDE_INSTALL_PLUGINDIR}/kf6/parts)
install(FILES de.erichseifert.rstxpart.metainfo.xml DESTINATION ${KDE_INSTALL_METAINFODIR})
