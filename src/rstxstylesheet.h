/*
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#ifndef RSTXSTYLESHEET_H
#define RSTXSTYLESHEET_H

// Qt
#include <QString>

class QPalette;

namespace RstxStyleSheet
{

/**
 * The stylesheet of the page: the rules of rstx's stylesheet for Qt
 * (rstx_render::html::QT_CSS), with colours from @p palette and KDE's
 * colour scheme instead of colours for a light background, and the
 * colours of highlighted code from Kate's theme for @p palette. Building it
 * takes some milliseconds: keep it until the palette changes.
 */
QString forPalette(const QPalette &palette);

}

#endif
