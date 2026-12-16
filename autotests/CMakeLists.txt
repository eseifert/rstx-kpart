# SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>
# SPDX-License-Identifier: LGPL-2.1-or-later

include(ECMAddTests)

ecm_add_test(rendertest.cpp
    TEST_NAME rendertest
    LINK_LIBRARIES rstxrenderer Qt6::Test
)
