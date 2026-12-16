# SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>
# SPDX-License-Identifier: LGPL-2.1-or-later

include(ECMAddTests)

ecm_add_test(rendertest.cpp
    TEST_NAME rendertest
    LINK_LIBRARIES rstxrenderer Qt6::Test rstx::rstx
)

ecm_add_test(parttest.cpp
    TEST_NAME parttest
    LINK_LIBRARIES KF6::Parts KF6::WidgetsAddons Qt6::Test Qt6::Widgets
)
target_compile_definitions(parttest PRIVATE RSTXPART_PLUGIN="$<TARGET_FILE:rstxpart>")
# The part's widgets need a display; the offscreen platform needs none.
set_tests_properties(parttest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
