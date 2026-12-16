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
    RstxPart(QWidget *parentWidget, QObject *parent, const KPluginMetaData &metaData);
    ~RstxPart() override;

    RstxView *view() const;

protected: // KParts::ReadOnlyPart API
    bool openFile() override;

    bool doOpenStream(const QString &mimeType) override;
    bool doWriteStream(const QByteArray &data) override;
    bool doCloseStream() override;

    bool closeUrl() override;

private:
    void setupActions();
    /// Renders @p source, from the local file @p filePath if not empty,
    /// and shows it with links relative to @p baseUrl.
    void showSource(const QByteArray &source, const QString &filePath, const QUrl &baseUrl);
    void clear();

    void prepareViewStateRestoringOnReload();
    void restoreScrollPosition();

    QTextDocument *m_document;
    RstxView *m_view;
    QAction *m_copySelectionAction;
    QAction *m_selectAllAction;

    QByteArray m_streamedData;

    QUrl m_previousUrl;
    QPoint m_previousScrollPosition;
};

#endif
