/*
    SPDX-FileCopyrightText: 2017, 2020 Friedrich W. H. Kossebau <kossebau@kde.org>
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include "rstxpart.h"

// part
#include "rstxbrowserextension.h"
#include "rstxdocument.h"
#include "rstxrenderer.h"
#include "rstxview.h"
// KF
#include <KActionCollection>
#include <KFileItem>
#include <KLocalizedString>
#include <KParts/OpenUrlArguments>
#include <KPluginMetaData>
#include <KStandardActions>
// Qt
#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QFile>
#include <QFileInfo>
#include <QMenu>
#include <QMimeData>
#include <QMimeDatabase>
#include <QVBoxLayout>

RstxPart::RstxPart(QWidget *parentWidget, QObject *parent, const KPluginMetaData &metaData, Modus modus)
    : KParts::ReadOnlyPart(parent, metaData)
    , m_modus(modus)
    , m_document(new RstxDocument(this))
    , m_view(new RstxView(m_document, parentWidget))
    , m_browserExtension(new RstxBrowserExtension(this))
{
    auto *mainLayout = new QVBoxLayout;
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(m_view);

    auto *mainWidget = new QWidget(parentWidget);
    mainWidget->setLayout(mainLayout);
    setWidget(mainWidget);

    setXMLFile(QStringLiteral("rstxpartui.rc"));

    connect(m_view, &RstxView::anchorClicked, this, &RstxPart::handleLinkClicked);
    connect(m_view, &RstxView::contextMenuRequested, this, &RstxPart::handleContextMenuRequest);
    connect(m_view, qOverload<const QUrl &>(&RstxView::highlighted), this, &RstxPart::showHoveredLink);
    if (m_modus == BrowserViewModus) {
        connect(m_view, &RstxView::copyAvailable, m_browserExtension, &RstxBrowserExtension::updateCopyAction);
    }
    setupActions();
}

RstxPart::~RstxPart() = default;

RstxView *RstxPart::view() const
{
    return m_view;
}

QAction *RstxPart::copySelectionAction() const
{
    return m_copySelectionAction;
}

void RstxPart::setupActions()
{
    // A browser host has its own copy action, which the extension serves.
    QObject *copyParent = (m_modus == BrowserViewModus) ? static_cast<QObject *>(this) : actionCollection();
    m_copySelectionAction = KStandardActions::copy(m_view, &RstxView::copy, copyParent);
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
    m_document->setResourceRoot(filePath.isEmpty() ? QString() : QFileInfo(filePath).absolutePath());
    if (result.error.isEmpty()) {
        m_document->setHtml(result.html);
    } else {
        m_document->setPlainText(i18nc("@info", "The document cannot be shown: %1", result.error));
    }
}

QUrl RstxPart::resolvedUrl(const QUrl &url) const
{
    QUrl resolved = url;
    if (resolved.isRelative()) {
        resolved = m_document->baseUrl().resolved(resolved);
    }
    return resolved.adjusted(QUrl::NormalizePathSegments);
}

void RstxPart::handleLinkClicked(const QUrl &url)
{
    // Links within the document (internal targets, sections, footnotes)
    // are fragments only.
    if (url.isRelative() && url.path().isEmpty() && url.hasFragment()) {
        m_view->scrollToAnchor(url.fragment());
        return;
    }
    const QUrl resolved = resolvedUrl(url);
    if (m_modus == BrowserViewModus) {
        m_browserExtension->requestOpenUrl(resolved);
    } else {
        QDesktopServices::openUrl(resolved);
    }
}

void RstxPart::handleContextMenuRequest(QPoint globalPos, const QUrl &linkUrl, bool hasSelection)
{
    const QUrl resolved = linkUrl.isValid() ? resolvedUrl(linkUrl) : QUrl();
    if (m_modus == BrowserViewModus) {
        m_browserExtension->requestContextMenu(globalPos, resolved, hasSelection);
        return;
    }

    QMenu menu(m_view);
    if (!resolved.isValid()) {
        menu.addAction(hasSelection ? m_copySelectionAction : m_selectAllAction);
    } else {
        QAction *openAction = menu.addAction(i18nc("@action", "Open Link"));
        connect(openAction, &QAction::triggered, this, [this, linkUrl] {
            handleLinkClicked(linkUrl);
        });
        menu.addSeparator();
        menu.addAction(createCopyLinkAction(&menu, resolved));
    }
    menu.exec(globalPos);
}

QAction *RstxPart::createCopyLinkAction(QObject *parent, const QUrl &url) const
{
    auto *action = new QAction(parent);
    const bool email = url.scheme() == QLatin1String("mailto");
    action->setText(email ? i18nc("@action", "&Copy Email Address") : i18nc("@action", "Copy Link &URL"));
    connect(action, &QAction::triggered, parent, [url, email] {
        auto *data = new QMimeData;
        if (email) {
            data->setText(url.path());
        } else {
            data->setUrls({url});
        }
        QApplication::clipboard()->setMimeData(data, QClipboard::Clipboard);
    });
    return action;
}

void RstxPart::showHoveredLink(const QUrl &url)
{
    QUrl linkUrl = url.isValid() ? resolvedUrl(url) : QUrl();
    QString message;
    KFileItem fileItem;
    if (linkUrl.isValid()) {
        // Protect the user against URL spoofing.
        linkUrl.setUserName(QString());
        message = linkUrl.toDisplayString();
        if (!linkUrl.scheme().isEmpty() && linkUrl.scheme() != QLatin1String("mailto")) {
            fileItem = KFileItem(linkUrl, QString(), KFileItem::Unknown);
        }
    }
    Q_EMIT m_browserExtension->mouseOverInfo(fileItem);
    Q_EMIT setStatusBarText(message);
}

void RstxPart::clear()
{
    m_document->clear();
    m_document->setBaseUrl(QUrl());
    m_document->setResourceRoot(QString());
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
