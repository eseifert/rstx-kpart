/*
    SPDX-FileCopyrightText: 2017, 2020 Friedrich W. H. Kossebau <kossebau@kde.org>
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include "rstxpart.h"

// part
#include "rstxbrowserextension.h"
#include "rstxdocument.h"
#include "rstxfindbar.h"
#include "rstxstylesheet.h"
#include "rstxview.h"
// KF
#include <KActionCollection>
#include <KConfigGroup>
#include <KFileItem>
#include <KLocalizedString>
#include <KMessageWidget>
#include <KParts/OpenUrlArguments>
#include <KPluginMetaData>
#include <KSharedConfig>
#include <KStandardActions>
#include <KToggleAction>
// Qt
#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QFile>
#include <QFileInfo>
#include <QMenu>
#include <QMimeData>
#include <QMimeDatabase>
#include <QShortcut>
#include <QVBoxLayout>

RstxPart::RstxPart(QWidget *parentWidget, QObject *parent, const KPluginMetaData &metaData, Modus modus)
    : KParts::ReadOnlyPart(parent, metaData)
    , m_modus(modus)
    , m_document(new RstxDocument(this))
    , m_view(new RstxView(m_document, parentWidget))
    , m_messageWidget(new KMessageWidget(parentWidget))
    , m_findBar(new RstxFindBar(m_view, parentWidget))
    , m_browserExtension(new RstxBrowserExtension(this))
{
    auto *mainLayout = new QVBoxLayout;
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    // The messages are escaped; one line would not look like rich text.
    m_messageWidget->setTextFormat(Qt::RichText);
    m_messageWidget->setWordWrap(true);
    m_messageWidget->setCloseButtonVisible(false);
    m_messageWidget->hide();
    mainLayout->addWidget(m_messageWidget);
    mainLayout->addWidget(m_view);
    m_findBar->hide();
    mainLayout->addWidget(m_findBar);

    auto *mainWidget = new QWidget(parentWidget);
    mainWidget->setLayout(mainLayout);
    setWidget(mainWidget);

    setXMLFile(QStringLiteral("rstxpartui.rc"));

    connect(m_view, &RstxView::anchorClicked, this, &RstxPart::handleLinkClicked);
    connect(m_view, &RstxView::contextMenuRequested, this, &RstxPart::handleContextMenuRequest);
    // The page's colours come from the palette.
    m_styleSheet = RstxStyleSheet::forPalette(m_view->palette());
    connect(m_view, &RstxView::paletteChanged, this, [this] {
        m_styleSheet = RstxStyleSheet::forPalette(m_view->palette());
        rerender();
    });
    connect(m_view, qOverload<const QUrl &>(&RstxView::highlighted), this, &RstxPart::showHoveredLink);
    if (m_modus == BrowserViewModus) {
        connect(m_view, &RstxView::copyAvailable, m_browserExtension, &RstxBrowserExtension::updateCopyAction);
    }
    readSettings();
    setupActions();
}

RstxPart::~RstxPart() = default;

static KConfigGroup settingsGroup()
{
    return KSharedConfig::openConfig(QStringLiteral("rstxpartrc"))->group(QStringLiteral("Rendering"));
}

void RstxPart::readSettings()
{
    const KConfigGroup group = settingsGroup();
    m_settings.sphinx = group.readEntry("SphinxDirectives", true);
    m_settings.fileInsertion = group.readEntry("FileInsertion", true);
}

void RstxPart::writeSettings()
{
    KConfigGroup group = settingsGroup();
    group.writeEntry("SphinxDirectives", m_settings.sphinx);
    group.writeEntry("FileInsertion", m_settings.fileInsertion);
    // The configuration is written when the last reference to it goes.
}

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

    m_findAction = KStandardActions::find(m_findBar, &RstxFindBar::startSearch, actionCollection());
    m_findNextAction = KStandardActions::findNext(m_findBar, &RstxFindBar::searchNext, actionCollection());
    m_findPreviousAction = KStandardActions::findPrev(m_findBar, &RstxFindBar::searchPrevious, actionCollection());
    for (QAction *action : {m_findAction, m_findNextAction, m_findPreviousAction}) {
        m_view->addAction(action);
    }
    enableFind(false);
    auto *closeFindBarShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), widget());
    closeFindBarShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(closeFindBarShortcut, &QShortcut::activated, m_findBar, &RstxFindBar::hide);

    m_sphinxAction = new KToggleAction(i18nc("@option:check", "&Sphinx Directives and Roles"), this);
    m_sphinxAction->setToolTip(i18nc("@info:tooltip", "Render the directives and roles of Sphinx that make sense in a single document"));
    m_sphinxAction->setChecked(m_settings.sphinx);
    actionCollection()->addAction(QStringLiteral("rstx_sphinx"), m_sphinxAction);
    connect(m_sphinxAction, &QAction::toggled, this, [this](bool checked) {
        m_settings.sphinx = checked;
        writeSettings();
        rerender();
    });

    m_fileInsertionAction = new KToggleAction(i18nc("@option:check", "&Include Files"), this);
    m_fileInsertionAction->setToolTip(i18nc("@info:tooltip", "Let directives such as include read files from the document's folder and below"));
    m_fileInsertionAction->setChecked(m_settings.fileInsertion);
    actionCollection()->addAction(QStringLiteral("rstx_file_insertion"), m_fileInsertionAction);
    connect(m_fileInsertionAction, &QAction::toggled, this, [this](bool checked) {
        m_settings.fileInsertion = checked;
        writeSettings();
        rerender();
    });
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
    m_source = source;
    m_filePath = filePath;
    m_baseUrl = baseUrl;

    const RstxRenderer::Result result = RstxRenderer::render(source, filePath, m_settings);
    m_document->setBaseUrl(baseUrl.adjusted(QUrl::RemoveFilename));
    m_document->setResourceRoot(filePath.isEmpty() ? QString() : QFileInfo(filePath).absolutePath());
    if (result.error.isEmpty()) {
        // Before setHtml, which applies it.
        m_document->setDefaultStyleSheet(m_styleSheet);
        m_document->setHtml(result.html);
    } else {
        m_document->clear();
    }
    showMessages(result.error, result.diagnostics);
    enableFind(true);
}

void RstxPart::rerender()
{
    const QPoint position = m_view->scrollPosition();
    showSource(m_source, m_filePath, m_baseUrl);
    m_view->setScrollPosition(position);
}

void RstxPart::showMessages(const QString &error, const QList<RstxRenderer::Diagnostic> &diagnostics)
{
    if (!error.isEmpty()) {
        m_messageWidget->setMessageType(KMessageWidget::Error);
        m_messageWidget->setText(i18nc("@info", "The document cannot be shown: %1", error.toHtmlEscaped()));
        m_messageWidget->show();
        return;
    }
    if (diagnostics.isEmpty()) {
        m_messageWidget->hide();
        return;
    }
    // The first few: the preview is no list of problems, and an editor's
    // language server shows them all.
    constexpr int shown = 3;
    bool errors = false;
    QStringList lines;
    for (const RstxRenderer::Diagnostic &diagnostic : diagnostics) {
        errors = errors || diagnostic.level >= 3;
        if (lines.size() < shown) {
            const QString message = diagnostic.message.toHtmlEscaped();
            lines.append(diagnostic.line > 0 ? i18nc("@info line number, message", "Line %1: %2", diagnostic.line, message) : message);
        }
    }
    if (diagnostics.size() > shown) {
        lines.append(i18ncp("@info", "… and %1 more problem", "… and %1 more problems", diagnostics.size() - shown));
    }
    m_messageWidget->setMessageType(errors ? KMessageWidget::Error : KMessageWidget::Warning);
    m_messageWidget->setText(lines.join(QLatin1String("<br>")));
    m_messageWidget->show();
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
        if (hasSelection) {
            menu.addAction(m_copySelectionAction);
        } else {
            menu.addAction(m_selectAllAction);
            if (m_findBar->isHidden()) {
                menu.addAction(m_findAction);
            }
        }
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
    m_messageWidget->hide();
    m_source.clear();
    m_filePath.clear();
    m_baseUrl.clear();
    enableFind(false);
}

void RstxPart::enableFind(bool enabled)
{
    for (QAction *action : {m_findAction, m_findNextAction, m_findPreviousAction}) {
        action->setEnabled(enabled);
    }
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
