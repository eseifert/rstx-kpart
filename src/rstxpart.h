/*
    SPDX-FileCopyrightText: 2017, 2020 Friedrich W. H. Kossebau <kossebau@kde.org>
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#ifndef RSTXPART_H
#define RSTXPART_H

// KF
#include <KParts/ReadOnlyPart>
// part
#include "rstxrenderer.h"
// Qt
#include <QByteArray>
#include <QPoint>
#include <QUrl>

class KMessageWidget;
class KToggleAction;
class RstxBrowserExtension;
class RstxFindBar;
class RstxDocument;
class RstxView;
class KPluginMetaData;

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
    /// Renders the source shown again, after a change of the settings.
    void rerender();
    void readSettings();
    void writeSettings();
    void clear();
    void enableFind(bool enabled);
    /// Shows why the input was refused, or the problems in the document.
    void showMessages(const QString &error, const QList<RstxRenderer::Diagnostic> &diagnostics);

    void prepareViewStateRestoringOnReload();
    void restoreScrollPosition();

    const Modus m_modus;
    RstxDocument *m_document;
    RstxView *m_view;
    KMessageWidget *m_messageWidget;
    RstxFindBar *m_findBar;
    RstxBrowserExtension *const m_browserExtension;
    QAction *m_copySelectionAction;
    QAction *m_selectAllAction;
    QAction *m_findAction;
    QAction *m_findNextAction;
    QAction *m_findPreviousAction;
    KToggleAction *m_sphinxAction;
    KToggleAction *m_fileInsertionAction;

    RstxRenderer::Settings m_settings;
    /// The page's stylesheet, for the view's palette.
    QString m_styleSheet;
    /// What is shown, for rerender.
    QByteArray m_source;
    QString m_filePath;
    QUrl m_baseUrl;

    QByteArray m_streamedData;

    QUrl m_previousUrl;
    QPoint m_previousScrollPosition;
};

#endif
