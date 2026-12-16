/*
    SPDX-FileCopyrightText: 2020 Friedrich W. H. Kossebau <kossebau@kde.org>
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include "rstxview.h"

// Qt
#include <QContextMenuEvent>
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

void RstxView::contextMenuEvent(QContextMenuEvent *event)
{
    const QUrl linkUrl(anchorAt(event->pos()));
    // Only report a selection if the menu is not for a link.
    const bool hasSelection = !linkUrl.isValid() && this->hasSelection();
    Q_EMIT contextMenuRequested(event->globalPos(), linkUrl, hasSelection);
    event->accept();
}

void RstxView::changeEvent(QEvent *event)
{
    QTextBrowser::changeEvent(event);
    if (event->type() == QEvent::PaletteChange) {
        Q_EMIT paletteChanged();
    }
}

#include "moc_rstxview.cpp"
