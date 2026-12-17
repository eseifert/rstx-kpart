/*
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include "rstxrenderer.h"

// rstx, for the options its version has
#include <rstx.h>

// C++
#include <algorithm>

// Qt
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class RenderTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void rendersPageForQt();
    void sphinxDirectives();
    void sphinxProblemsInPage();
    void highlightsCode();
    void rawIsDisabled();
    void includesBelowDocumentDirectory();
    void includesOutsideAreRefused();
    void noFilesWithoutPath();
    void noFilesWhenDisabled();
    void invalidUtf8IsReplaced();

private:
    static bool reports(const RstxRenderer::Result &result, QLatin1String message);
    QString write(const QString &relativePath, const QByteArray &text);

    QTemporaryDir m_dir;
};

void RenderTest::initTestCase()
{
    QVERIFY(m_dir.isValid());
    QVERIFY(QDir(m_dir.path()).mkdir(QStringLiteral("docs")));
    write(QStringLiteral("docs/part.rst"), "Included *part*.\n");
    write(QStringLiteral("secret.rst"), "Secret text.\n");
}

QString RenderTest::write(const QString &relativePath, const QByteArray &text)
{
    const QString path = m_dir.filePath(relativePath);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(text) != text.size()) {
        qFatal("cannot write %s", qPrintable(path));
    }
    return path;
}

bool RenderTest::reports(const RstxRenderer::Result &result, QLatin1String message)
{
    return std::any_of(result.diagnostics.cbegin(), result.diagnostics.cend(), [message](const RstxRenderer::Diagnostic &diagnostic) {
        return diagnostic.message.contains(message);
    });
}

void RenderTest::rendersPageForQt()
{
    const auto result = RstxRenderer::render("Hello, *world*!\n\n.. note:: Look.\n", QString(), {});
    QVERIFY(result.error.isEmpty());
    QVERIFY(result.html.contains(QLatin1String("<html")));
    QVERIFY(result.html.contains(QLatin1String("<em>world</em>")));
    // The Qt profile draws admonitions as tables, and writes no HTML5
    // sectioning elements.
    QVERIFY(result.html.contains(QLatin1String("<table")));
    QVERIFY(!result.html.contains(QLatin1String("<main")));
    // The part brings the stylesheet, with the desktop's colours.
    QVERIFY(!result.html.contains(QLatin1String("<style")));
}

void RenderTest::sphinxDirectives()
{
    const QByteArray source = ".. versionadded:: 1.2\n";
    const auto sphinx = RstxRenderer::render(source, QString(), {});
    QVERIFY(sphinx.html.contains(QLatin1String("Added in version 1.2")));
    QVERIFY(sphinx.diagnostics.isEmpty());

    RstxRenderer::Settings settings;
    settings.sphinx = false;
    const auto docutils = RstxRenderer::render(source, QString(), settings);
    QVERIFY(reports(docutils, QLatin1String("Unknown directive type")));
    // Unlike Sphinx, docutils shows the messages in the page.
    QVERIFY(docutils.html.contains(QLatin1String("Unknown directive type")));
}

void RenderTest::sphinxProblemsInPage()
{
    const auto result = RstxRenderer::render("A `b\n", QString(), {});
    QVERIFY(reports(result, QLatin1String("Inline interpreted text or phrase reference start-string without end-string.")));
#ifdef RSTX_OPT_KEEP_WARNINGS
    QVERIFY(result.html.contains(QLatin1String("class=\"system-message\"")));
#else
    // Sphinx removes the messages from its pages, and so does rstx 0.4.1.
    QVERIFY(!result.html.contains(QLatin1String("class=\"system-message\"")));
#endif
}

void RenderTest::highlightsCode()
{
    // Tokens with Pygments' short class names, in Sphinx's markup and in
    // docutils', which the part's stylesheet colours.
    const QByteArray source = ".. code:: python\n\n   def f(): pass  # comment\n";
    const auto sphinx = RstxRenderer::render(source, QString(), {});
    QVERIFY(sphinx.html.contains(QLatin1String("<div class=\"highlight\">")));
    QVERIFY(sphinx.html.contains(QLatin1String("<span class=\"k\">def</span>")));
    QVERIFY(sphinx.html.contains(QLatin1String("<span class=\"c1\"># comment</span>")));

    RstxRenderer::Settings settings;
    settings.sphinx = false;
    const auto docutils = RstxRenderer::render(source, QString(), settings);
    // A <pre> (rstx 0.4.1), or a table around it.
    QVERIFY(docutils.html.contains(QLatin1String("class=\"code python")));
    QVERIFY(docutils.html.contains(QLatin1String("<span class=\"k\">def</span>")));
    QVERIFY(docutils.diagnostics.isEmpty());
}

void RenderTest::rawIsDisabled()
{
    const QString path = m_dir.filePath(QStringLiteral("docs/index.rst"));
    const auto result = RstxRenderer::render(".. raw:: html\n\n   <b>raw</b>\n", path, {});
    QVERIFY(!result.html.contains(QLatin1String("<b>raw</b>")));
    QVERIFY(reports(result, QLatin1String("directive disabled")));
}

void RenderTest::includesBelowDocumentDirectory()
{
    const QString path = m_dir.filePath(QStringLiteral("docs/index.rst"));
    const auto result = RstxRenderer::render(".. include:: part.rst\n", path, {});
    QVERIFY(result.html.contains(QLatin1String("Included <em>part</em>.")));
    QVERIFY(result.diagnostics.isEmpty());
}

void RenderTest::includesOutsideAreRefused()
{
    const QString path = m_dir.filePath(QStringLiteral("docs/index.rst"));
    const QByteArray absolute = m_dir.filePath(QStringLiteral("secret.rst")).toUtf8();
    for (const QByteArray &target : {QByteArray("../secret.rst"), absolute}) {
        const auto result = RstxRenderer::render(".. include:: " + target + "\n", path, {});
        QVERIFY(!result.html.contains(QLatin1String("Secret text.")));
        QVERIFY(reports(result, QLatin1String("Problems with")));
    }
}

void RenderTest::noFilesWithoutPath()
{
    const auto result = RstxRenderer::render(".. include:: part.rst\n", QString(), {});
    QVERIFY(!result.html.contains(QLatin1String("Included")));
    QVERIFY(reports(result, QLatin1String("directive disabled")));
}

void RenderTest::noFilesWhenDisabled()
{
    RstxRenderer::Settings settings;
    settings.fileInsertion = false;
    const QString path = m_dir.filePath(QStringLiteral("docs/index.rst"));
    const auto result = RstxRenderer::render(".. include:: part.rst\n", path, settings);
    QVERIFY(!result.html.contains(QLatin1String("Included")));
    QVERIFY(reports(result, QLatin1String("directive disabled")));
}

void RenderTest::invalidUtf8IsReplaced()
{
    const auto result = RstxRenderer::render("caf\xe9\n", QString(), {});
    QVERIFY(result.error.isEmpty());
    QVERIFY(result.html.contains(QStringLiteral("caf�")));
}

QTEST_GUILESS_MAIN(RenderTest)

#include "rendertest.moc"
