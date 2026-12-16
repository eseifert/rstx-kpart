/*
    SPDX-FileCopyrightText: 2020 Friedrich W. H. Kossebau <kossebau@kde.org>
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include "rstxview.h"

// Qt
#include <QScrollBar>

RstxView::RstxView(QTextDocument *document, QWidget *parent)
    : QTextBrowser(parent)
{
    // The part decides where links go.
    setOpenLinks(false);
    setDocument(document);
}

bool RstxView::hasSelection() const
{
    return textCursor().hasSelection();
}

void RstxView::setScrollPosition(QPoint offset)
{
    horizontalScrollBar()->setValue(offset.x());
    verticalScrollBar()->setValue(offset.y());
}

QPoint RstxView::scrollPosition() const
{
    return {horizontalScrollBar()->value(), verticalScrollBar()->value()};
}

#include "moc_rstxview.cpp"
