/*
    SPDX-FileCopyrightText: 2017, 2020 Friedrich W. H. Kossebau <kossebau@kde.org>
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include "rstxpartfactory.h"

// part
#include "rstxpart.h"

QObject *RstxPartFactory::create(const char *iface, QWidget *parentWidget, QObject *parent, const QVariantList &args)
{
    const bool browserView = args.contains(QStringLiteral("Browser/View")) || qstrcmp(iface, "Browser/View") == 0;
    return new RstxPart(parentWidget, parent, metaData(), browserView ? RstxPart::BrowserViewModus : RstxPart::ReadOnlyModus);
}

#include "moc_rstxpartfactory.cpp"
