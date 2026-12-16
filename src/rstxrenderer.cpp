/*
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include "rstxrenderer.h"

// rstx
#include <rstx.hpp>
// Qt
#include <QDateTime>
#include <QFileInfo>

namespace RstxRenderer
{

static rstx::Options parseOptions(const QString &filePath, const Settings &settings)
{
    rstx::Options options;
    // Previews of files in another encoding show U+FFFD instead of nothing.
    options.set(RSTX_OPT_LOSSY_UTF8, 1);
    // The date directive formats the time of rendering, as docutils' does.
    options.set(RSTX_OPT_DATE, QDateTime::currentSecsSinceEpoch());
    options.set(RSTX_OPT_DIALECT, settings.sphinx ? RSTX_DIALECT_SPHINX : RSTX_DIALECT_DOCUTILS);
    // Pygments' short class names, which the part's stylesheet colours.
    // Sphinx's directives highlight as Sphinx does, with the same names.
    options.set(RSTX_OPT_SYNTAX_HIGHLIGHT, RSTX_SYNTAX_HIGHLIGHT_SHORT);
#ifdef RSTX_OPT_KEEP_WARNINGS
    // The page shows problems where they are, as with docutils' directives
    // alone; Sphinx removes them. The rstx releases after 0.4.1 have the
    // option; a library without it, which a patch release's header would
    // not tell apart, refuses it, and the messages are left out.
    try {
        options.set(RSTX_OPT_KEEP_WARNINGS, 1);
    } catch (const rstx::Error &) {
    }
#endif
    if (filePath.isEmpty()) {
        return options;
    }
    // Directives give paths relative to the source's directory, so with
    // an absolute source name the files they ask for have absolute paths,
    // which the file root checks.
    options.set(RSTX_OPT_SOURCE_NAME, filePath.toStdString());
    if (settings.fileInsertion) {
        try {
            options.file_root(QFileInfo(filePath).absolutePath().toStdString());
        } catch (const rstx::Error &) {
            // The directory is gone: no file can be read.
        }
    }
    return options;
}

Result render(const QByteArray &source, const QString &filePath, const Settings &settings)
{
    Result result;
    try {
        const rstx::Options options = parseOptions(filePath, settings);
        const rstx::Document document = rstx::parse(std::string_view(source.constData(), source.size()), options);
        rstx::RenderOptions renderOptions;
        renderOptions.set(RSTX_RENDER_PROFILE, RSTX_HTML_PROFILE_QT);
        // No stylesheet: rstx's has colours for a light background; the
        // part gives the page one with the colours of the desktop.
        renderOptions.set(RSTX_RENDER_STYLESHEET_LINKS, std::string_view());
        const std::string html = document.render(RSTX_FORMAT_HTML_PAGE, renderOptions);
        result.html = QString::fromUtf8(html.data(), html.size());
        for (const rstx::Diagnostic &diagnostic : document.diagnostics()) {
            if (diagnostic.level >= 2) {
                result.diagnostics.append({diagnostic.level,
                                           static_cast<int>(diagnostic.line),
                                           QString::fromUtf8(diagnostic.message.data(), diagnostic.message.size())});
            }
        }
    } catch (const rstx::Error &error) {
        result.error = QString::fromUtf8(error.what());
    }
    return result;
}

}
