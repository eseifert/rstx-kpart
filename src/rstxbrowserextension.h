/*
    SPDX-FileCopyrightText: 2017, 2020 Friedrich W. H. Kossebau <kossebau@kde.org>
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#ifndef RSTXBROWSEREXTENSION_H
#define RSTXBROWSEREXTENSION_H

// KF
#include <KParts/NavigationExtension>
// Qt
#include <QPoint>

class KActionCollection;
class RstxPart;

/**
 * Lets a browser host (such as Konqueror) open links and fill the context
 * menu (after markdownpart's MarkdownBrowserExtension).
 */
class RstxBrowserExtension : public KParts::NavigationExtension
{
    Q_OBJECT

public:
    explicit RstxBrowserExtension(RstxPart *part);

    int xOffset() override;
    int yOffset() override;

public Q_SLOTS:
    void copy();

    void updateCopyAction(bool enabled);
    void requestOpenUrl(const QUrl &url);
    void requestContextMenu(QPoint globalPos, const QUrl &linkUrl, bool hasSelection);

private:
    RstxPart *m_part;
    KActionCollection *m_contextMenuActionCollection;
};

#endif
