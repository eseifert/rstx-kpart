# SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>
# SPDX-License-Identifier: LGPL-2.1-or-later

cmake_minimum_required(VERSION 3.16)

project(rstxpart VERSION 0.1.0)

set(QT_MIN_VERSION "6.7.0")
set(KF_MIN_VERSION "6.3.0")
# The first release with every function and option of rstx's C API the
# part uses.
set(RSTX_MIN_VERSION "0.4.2")

find_package(ECM ${KF_MIN_VERSION} REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH} ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(ECMDeprecationSettings)
include(FeatureSummary)

find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS
    Widgets
)
find_package(KF6 ${KF_MIN_VERSION} REQUIRED COMPONENTS
    ColorScheme
    I18n
    KIO
    Parts
    SyntaxHighlighting
    WidgetsAddons
)
find_package(rstx ${RSTX_MIN_VERSION} REQUIRED)
set_package_properties(rstx PROPERTIES
    TYPE REQUIRED
    PURPOSE "Parses and renders reStructuredText"
)

ecm_set_disabled_deprecation_versions(
    QT 6.10.0
    KF 6.17.0
)
add_definitions(-DQT_NO_CONTEXTLESS_CONNECT)

add_subdirectory(src)
# The translations, which KDE's release scripts put into po/.
ki18n_install(po)
if(BUILD_TESTING)
    find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS Test)
    add_subdirectory(autotests)
endif()

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
