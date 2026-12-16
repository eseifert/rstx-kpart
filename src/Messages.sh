#! /usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>
# SPDX-License-Identifier: LGPL-2.1-or-later

# Extracts the messages to translate, run by KDE's scripty.
$EXTRACTRC `find . -name \*.rc` >> rc.cpp
$XGETTEXT `find . -name \*.cpp` -o $podir/rstxpart.pot
