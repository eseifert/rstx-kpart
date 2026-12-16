/*
    SPDX-FileCopyrightText: 2020 Friedrich W. H. Kossebau <kossebau@kde.org>
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#ifndef RSTXVIEW_H
#define RSTXVIEW_H

// Qt
#include <QTextBrowser>

/**
 * Shows the rendered document (after markdownpart's MarkdownView).
 */
class RstxView : public QTextBrowser
{
    Q_OBJECT

public:
    RstxView(QTextDocument *document, QWidget *parent);

    bool hasSelection() const;

    void setScrollPosition(QPoint offset);
    QPoint scrollPosition() const;
};

#endif
