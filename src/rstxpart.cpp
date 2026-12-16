/*
    SPDX-FileCopyrightText: 2017, 2020 Friedrich W. H. Kossebau <kossebau@kde.org>
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include "rstxpart.h"

// part
#include "rstxrenderer.h"
#include "rstxview.h"
// KF
#include <KActionCollection>
#include <KLocalizedString>
#include <KParts/OpenUrlArguments>
#include <KPluginMetaData>
#include <KStandardActions>
// Qt
#include <QFile>
#include <QMimeDatabase>
#include <QTextDocument>
#include <QVBoxLayout>

RstxPart::RstxPart(QWidget *parentWidget, QObject *parent, const KPluginMetaData &metaData)
    : KParts::ReadOnlyPart(parent, metaData)
    , m_document(new QTextDocument(this))
    , m_view(new RstxView(m_document, parentWidget))
{
    auto *mainLayout = new QVBoxLayout;
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(m_view);

    auto *mainWidget = new QWidget(parentWidget);
    mainWidget->setLayout(mainLayout);
    setWidget(mainWidget);

    setXMLFile(QStringLiteral("rstxpartui.rc"));
    setupActions();
}

RstxPart::~RstxPart() = default;

RstxView *RstxPart::view() const
{
    return m_view;
}

void RstxPart::setupActions()
{
    m_copySelectionAction = KStandardActions::copy(m_view, &RstxView::copy, actionCollection());
    m_copySelectionAction->setText(i18nc("@action", "&Copy Text"));
    m_copySelectionAction->setEnabled(m_view->hasSelection());
    connect(m_view, &RstxView::copyAvailable, m_copySelectionAction, &QAction::setEnabled);

    m_selectAllAction = KStandardActions::selectAll(m_view, &RstxView::selectAll, actionCollection());
    m_selectAllAction->setShortcutContext(Qt::WidgetShortcut);
    m_view->addAction(m_selectAllAction);
}

bool RstxPart::openFile()
{
    QFile file(localFilePath());
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QByteArray source = file.readAll();
    file.close();

    prepareViewStateRestoringOnReload();
    showSource(source, localFilePath(), QUrl::fromLocalFile(localFilePath()));
    restoreScrollPosition();
    return true;
}

bool RstxPart::doOpenStream(const QString &mimeType)
{
    const QMimeType mime = QMimeDatabase().mimeTypeForName(mimeType);
    if (!mime.inherits(QStringLiteral("text/x-rst"))) {
        return false;
    }
    m_streamedData.clear();
    return true;
}

bool RstxPart::doWriteStream(const QByteArray &data)
{
    m_streamedData.append(data);
    return true;
}

bool RstxPart::doCloseStream()
{
    prepareViewStateRestoringOnReload();
    // Kate's Preview plugin passes the document's URL, so that relative
    // paths resolve; only a local one lets directives read files.
    const QUrl documentUrl = url();
    showSource(m_streamedData, documentUrl.isLocalFile() ? documentUrl.toLocalFile() : QString(), documentUrl);
    restoreScrollPosition();
    m_streamedData.clear();
    return true;
}

bool RstxPart::closeUrl()
{
    // protect against repeated call if already closed
    const QUrl currentUrl = url();
    if (currentUrl.isValid()) {
        m_previousScrollPosition = m_view->scrollPosition();
        m_previousUrl = currentUrl;
    }
    clear();
    m_streamedData.clear();
    return ReadOnlyPart::closeUrl();
}

void RstxPart::showSource(const QByteArray &source, const QString &filePath, const QUrl &baseUrl)
{
    const RstxRenderer::Result result = RstxRenderer::render(source, filePath, RstxRenderer::Settings());
    m_document->setBaseUrl(baseUrl.adjusted(QUrl::RemoveFilename));
    if (result.error.isEmpty()) {
        m_document->setHtml(result.html);
    } else {
        m_document->setPlainText(i18nc("@info", "The document cannot be shown: %1", result.error));
    }
}

void RstxPart::clear()
{
    m_document->clear();
    m_document->setBaseUrl(QUrl());
}

void RstxPart::prepareViewStateRestoringOnReload()
{
    if (url() == m_previousUrl) {
        KParts::OpenUrlArguments args(arguments());
        args.setXOffset(m_previousScrollPosition.x());
        args.setYOffset(m_previousScrollPosition.y());
        setArguments(args);
    }
}

void RstxPart::restoreScrollPosition()
{
    const KParts::OpenUrlArguments args(arguments());
    m_view->setScrollPosition({args.xOffset(), args.yOffset()});
}

#include "moc_rstxpart.cpp"
