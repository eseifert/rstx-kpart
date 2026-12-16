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

Q_SIGNALS:
    /// The context menu was asked for at @p globalPos, over the link
    /// @p linkUrl (as written in the page) or none (invalid).
    void contextMenuRequested(QPoint globalPos, const QUrl &linkUrl, bool hasSelection);
    /// The palette changed, such as with the colour scheme.
    void paletteChanged();

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void updateDocumentMargin();
};

#endif
