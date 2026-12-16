/*
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#ifndef RSTXRENDERER_H
#define RSTXRENDERER_H

// Qt
#include <QByteArray>
#include <QList>
#include <QString>

/**
 * Turns reStructuredText into the HTML that Qt's rich text shows, through
 * rstx. This is the only part of the plugin that uses rstx.
 */
namespace RstxRenderer
{

struct Settings {
    /// Sphinx's directives and roles (rstx's single-document subset).
    bool sphinx = true;
    /// Directives such as include may read files below the document's
    /// directory.
    bool fileInsertion = true;
};

/// A problem rstx found in the document.
struct Diagnostic {
    /// docutils' levels: 0 debug, 1 info, 2 warning, 3 error, 4 severe.
    int level = 0;
    /// The line in the source, or 0 if there is none.
    int line = 0;
    QString message;
};

struct Result {
    /// A whole HTML page without a stylesheet, empty if the input was
    /// refused.
    QString html;
    /// The problems of warning level and above. The page shows them too,
    /// except with Sphinx's directives and an rstx without the option to
    /// keep them (0.4.1): Sphinx removes them from its pages.
    QList<Diagnostic> diagnostics;
    /// Why the input was refused (it is too large), empty otherwise.
    QString error;
};

/**
 * Renders @p source, the text of the file at @p filePath (an absolute
 * local path, or empty if the text has no local file; then no file may
 * be read).
 */
Result render(const QByteArray &source, const QString &filePath, const Settings &settings);

}

#endif
