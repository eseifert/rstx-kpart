/*
    SPDX-FileCopyrightText: 2017, 2020 Friedrich W. H. Kossebau <kossebau@kde.org>
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include "rstxbrowserextension.h"

// part
#include "rstxpart.h"
#include "rstxview.h"
// KF
#include <KActionCollection>
#include <KParts/OpenUrlArguments>
// Qt
#include <QMimeDatabase>

RstxBrowserExtension::RstxBrowserExtension(RstxPart *part)
    : KParts::NavigationExtension(part)
    , m_part(part)
    , m_contextMenuActionCollection(new KActionCollection(this))
{
    Q_EMIT enableAction("copy", m_part->view()->hasSelection());
}

int RstxBrowserExtension::xOffset()
{
    return m_part->view()->scrollPosition().x();
}

int RstxBrowserExtension::yOffset()
{
    return m_part->view()->scrollPosition().y();
}

void RstxBrowserExtension::copy()
{
    m_part->view()->copy();
}

void RstxBrowserExtension::updateCopyAction(bool enabled)
{
    Q_EMIT enableAction("copy", enabled);
}

void RstxBrowserExtension::requestOpenUrl(const QUrl &url)
{
    Q_EMIT openUrlRequest(url);
}

void RstxBrowserExtension::requestContextMenu(QPoint globalPos, const QUrl &linkUrl, bool hasSelection)
{
    m_contextMenuActionCollection->clear();

    PopupFlags flags = DefaultPopupItems | ShowBookmark;
    ActionGroupMap mapAction;
    QString mimeType;
    QUrl emitUrl;

    if (!linkUrl.isValid()) {
        emitUrl = m_part->url();
        mimeType = QStringLiteral("text/x-rst");
        if (hasSelection) {
            flags |= ShowTextSelectionItems;
            mapAction.insert(QStringLiteral("editactions"), {m_part->copySelectionAction()});
        }
    } else {
        flags |= IsLink;
        emitUrl = linkUrl;

        QMimeDatabase mimeDb;
        if (emitUrl.isLocalFile()) {
            mimeType = mimeDb.mimeTypeForUrl(emitUrl).name();
        } else {
            const QString fileName = emitUrl.fileName();
            if (!fileName.isEmpty() && !emitUrl.hasFragment() && !emitUrl.hasQuery()) {
                const QMimeType mime = mimeDb.mimeTypeForFile(fileName);
                if (!mime.isDefault()) {
                    mimeType = mime.name();
                }
            }
        }

        QList<QAction *> linkActions;
        if (hasSelection) {
            linkActions.append(m_part->copySelectionAction());
        }
        QAction *copyAction = m_part->createCopyLinkAction(m_contextMenuActionCollection, emitUrl);
        m_contextMenuActionCollection->addAction(QStringLiteral("copylinkurl"), copyAction);
        linkActions.append(copyAction);
        mapAction.insert(QStringLiteral("linkactions"), linkActions);
    }

    // Always emit popupMenu, even without actions of the part, so that the
    // host's own entries (in Konqueror "Bookmark this Location", ...) appear.
    KParts::OpenUrlArguments args;
    args.setMimeType(mimeType);
    Q_EMIT popupMenu(globalPos, emitUrl, static_cast<mode_t>(-1), args, flags, mapAction);
}

#include "moc_rstxbrowserextension.cpp"
