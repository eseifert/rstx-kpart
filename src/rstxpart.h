/*
    SPDX-FileCopyrightText: 2017, 2020 Friedrich W. H. Kossebau <kossebau@kde.org>
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#ifndef RSTXPART_H
#define RSTXPART_H

// KF
#include <KParts/ReadOnlyPart>
// Qt
#include <QByteArray>
#include <QPoint>
#include <QUrl>

class RstxBrowserExtension;
class RstxView;
class KPluginMetaData;
class QTextDocument;

/**
 * A read-only part that shows reStructuredText rendered (after
 * markdownpart's MarkdownPart). Hosts give it a file (openUrl) or the
 * text (the stream API, as Kate's Preview plugin does on every edit).
 */
class RstxPart : public KParts::ReadOnlyPart
{
    Q_OBJECT

public:
    enum Modus {
        ReadOnlyModus,
        /// In a browser (Konqueror): links and the context menu go to the
        /// host through the navigation extension.
        BrowserViewModus,
    };

    RstxPart(QWidget *parentWidget, QObject *parent, const KPluginMetaData &metaData, Modus modus);
    ~RstxPart() override;

    RstxView *view() const;
    QAction *copySelectionAction() const;
    /// An action that copies @p url (the address of a mailto: URL).
    QAction *createCopyLinkAction(QObject *parent, const QUrl &url) const;

protected: // KParts::ReadOnlyPart API
    bool openFile() override;

    bool doOpenStream(const QString &mimeType) override;
    bool doWriteStream(const QByteArray &data) override;
    bool doCloseStream() override;

    bool closeUrl() override;

private:
    void setupActions();

    /// @p url, as written in the page, relative to the document.
    QUrl resolvedUrl(const QUrl &url) const;
    void handleLinkClicked(const QUrl &url);
    void handleContextMenuRequest(QPoint globalPos, const QUrl &linkUrl, bool hasSelection);
    void showHoveredLink(const QUrl &url);
    /// Renders @p source, from the local file @p filePath if not empty,
    /// and shows it with links relative to @p baseUrl.
    void showSource(const QByteArray &source, const QString &filePath, const QUrl &baseUrl);
    void clear();

    void prepareViewStateRestoringOnReload();
    void restoreScrollPosition();

    const Modus m_modus;
    QTextDocument *m_document;
    RstxView *m_view;
    RstxBrowserExtension *const m_browserExtension;
    QAction *m_copySelectionAction;
    QAction *m_selectAllAction;

    QByteArray m_streamedData;

    QUrl m_previousUrl;
    QPoint m_previousScrollPosition;
};

#endif
