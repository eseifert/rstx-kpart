/*
    SPDX-FileCopyrightText: 2017, 2020 Friedrich W. H. Kossebau <kossebau@kde.org>
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#ifndef RSTXFINDBAR_H
#define RSTXFINDBAR_H

// Qt
#include <QTextDocument>
#include <QWidget>

class QLineEdit;
class QTextBrowser;
class QToolButton;

/**
 * Finds text in the page (after markdownpart's SearchToolBar).
 */
class RstxFindBar : public QWidget
{
    Q_OBJECT

public:
    explicit RstxFindBar(QTextBrowser *view, QWidget *parent);

    void startSearch();
    void searchNext();
    void searchPrevious();

protected:
    void hideEvent(QHideEvent *event) override;

private:
    void search(QTextDocument::FindFlags flags);

    QTextBrowser *const m_view;
    QLineEdit *m_textEdit;
    QToolButton *m_matchCaseButton;
};

#endif
