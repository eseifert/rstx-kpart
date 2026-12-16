/*
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

// KF
#include <KActionCollection>
#include <KConfigGroup>
#include <KMessageWidget>
#include <KParts/NavigationExtension>
#include <KParts/ReadOnlyPart>
#include <KPluginFactory>
#include <KPluginMetaData>
#include <KSharedConfig>
// Qt
#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QScrollBar>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QStyle>
#include <QStyleOption>
#include <QTemporaryDir>
#include <QTextCursor>
#include <QTextDocument>
#include <QTest>
#include <QTextBrowser>

#include <memory>

class PartTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();
    void metaData();
    void opensFile();
    void streamsText();
    void keepsTextOffTheFrame();
    void refusesOtherStreams();
    void keepsScrollPositionOnReload();
    void fragmentLinksScroll();
    void hoveredLinksAreResolved();
    void browserHostOpensLinks();
    void imagesOnlyFromDocumentDirectory();
    void noImagesWithoutLocalFile();
    void showsProblems();
    void settingsRerender();
    void coloursCode();
    void findsText();

private:
    void load(const QVariantList &args);
    QTextBrowser *view() const;
    void stream(const QByteArray &text, const QUrl &url);

    QTemporaryDir m_dir;
    std::unique_ptr<KParts::ReadOnlyPart> m_part;
};

void PartTest::initTestCase()
{
    // The part's settings go to a test location, not the user's.
    QStandardPaths::setTestModeEnabled(true);
    QVERIFY(m_dir.isValid());
}

void PartTest::init()
{
    KSharedConfig::openConfig(QStringLiteral("rstxpartrc"))->deleteGroup(QStringLiteral("Rendering"));
    load({});
}

void PartTest::load(const QVariantList &args)
{
    const KPluginMetaData metaData(QStringLiteral(RSTXPART_PLUGIN));
    QVERIFY(metaData.isValid());
    auto result = KPluginFactory::instantiatePlugin<KParts::ReadOnlyPart>(metaData, nullptr, args);
    QVERIFY2(result.plugin, qPrintable(result.errorString));
    m_part.reset(result.plugin);
    m_part->widget()->resize(400, 300);
    m_part->widget()->show();
}

void PartTest::cleanup()
{
    m_part.reset();
}

QTextBrowser *PartTest::view() const
{
    return m_part->widget()->findChild<QTextBrowser *>();
}

void PartTest::stream(const QByteArray &text, const QUrl &url)
{
    QVERIFY(m_part->openStream(QStringLiteral("text/x-rst"), url));
    QVERIFY(m_part->writeStream(text));
    QVERIFY(m_part->closeStream());
}

void PartTest::metaData()
{
    const KPluginMetaData metaData(QStringLiteral(RSTXPART_PLUGIN));
    QVERIFY(metaData.mimeTypes().contains(QLatin1String("text/x-rst")));
    QVERIFY(metaData.supportsMimeType(QStringLiteral("text/x-rst")));
}

void PartTest::opensFile()
{
    const QString path = m_dir.filePath(QStringLiteral("file.rst"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("Title\n=====\n\nSome *text*.\n");
    file.close();

    QVERIFY(m_part->openUrl(QUrl::fromLocalFile(path)));
    QVERIFY(view()->toPlainText().contains(QLatin1String("Some text.")));
    QCOMPARE(view()->document()->baseUrl(), QUrl::fromLocalFile(m_dir.path() + QLatin1Char('/')));
}

void PartTest::streamsText()
{
    const QUrl url = QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("streamed.rst")));
    stream("First *version*.\n", url);
    QVERIFY(view()->toPlainText().contains(QLatin1String("First version.")));
    stream("Second version.\n", url);
    QVERIFY(view()->toPlainText().contains(QLatin1String("Second version.")));
    QVERIFY(!view()->toPlainText().contains(QLatin1String("First")));
}

void PartTest::keepsTextOffTheFrame()
{
    QStyleOption option;
    option.state |= QStyle::State_Window;
    const qreal margin = view()->style()->pixelMetric(QStyle::PM_LayoutLeftMargin, &option);
    QVERIFY(margin > 4);
    stream("Text.\n", QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("margin.rst"))));
    QCOMPARE(view()->document()->documentMargin(), margin);
}

void PartTest::refusesOtherStreams()
{
    QVERIFY(!m_part->openStream(QStringLiteral("text/markdown"), QUrl()));
}

void PartTest::keepsScrollPositionOnReload()
{
    QByteArray text;
    for (int i = 0; i < 200; ++i) {
        text += "Paragraph " + QByteArray::number(i) + ".\n\n";
    }
    const QUrl url = QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("long.rst")));
    stream(text, url);
    QScrollBar *scrollBar = view()->verticalScrollBar();
    QVERIFY(scrollBar->maximum() > 100);
    scrollBar->setValue(100);

    stream(text + "Appended.\n", url);
    QCOMPARE(scrollBar->value(), 100);
}

void PartTest::fragmentLinksScroll()
{
    QByteArray text = "See `Target`_.\n\n";
    for (int i = 0; i < 200; ++i) {
        text += "Paragraph " + QByteArray::number(i) + ".\n\n";
    }
    text += "Target\n======\n\nHere.\n";
    stream(text, QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("links.rst"))));
    QCOMPARE(view()->verticalScrollBar()->value(), 0);
    Q_EMIT view()->anchorClicked(QUrl(QStringLiteral("#target")));
    QVERIFY(view()->verticalScrollBar()->value() > 0);
}

void PartTest::hoveredLinksAreResolved()
{
    stream("Text.\n", QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("index.rst"))));
    QSignalSpy spy(m_part.get(), &KParts::ReadOnlyPart::setStatusBarText);
    Q_EMIT view()->highlighted(QUrl(QStringLiteral("sub/../other.rst")));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toString(), QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("other.rst"))).toDisplayString());
}

void PartTest::browserHostOpensLinks()
{
    m_part.reset();
    load({QStringLiteral("Browser/View")});
    stream("Text.\n", QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("index.rst"))));
    KParts::NavigationExtension *extension = m_part->navigationExtension();
    QVERIFY(extension);
    QSignalSpy spy(extension, &KParts::NavigationExtension::openUrlRequest);
    Q_EMIT view()->anchorClicked(QUrl(QStringLiteral("other.rst")));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toUrl(), QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("other.rst"))));
}

void PartTest::imagesOnlyFromDocumentDirectory()
{
    QVERIFY(QDir(m_dir.path()).mkpath(QStringLiteral("docs")));
    for (const QString &name : {QStringLiteral("docs/image.png"), QStringLiteral("outside.png")}) {
        QFile file(m_dir.filePath(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("image");
    }
    QVERIFY(QFile::link(m_dir.filePath(QStringLiteral("outside.png")), m_dir.filePath(QStringLiteral("docs/link.png"))));
    stream("Text.\n", QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("docs/index.rst"))));

    // Images the part refuses are Qt's symbol of a missing image.
    auto load = [this](const QString &name) {
        const QVariant resource = view()->document()->resource(QTextDocument::ImageResource, QUrl(name));
        return resource.userType() == QMetaType::QByteArray ? resource.toByteArray() : QByteArray();
    };
    QCOMPARE(load(QStringLiteral("image.png")), QByteArray("image"));
    QCOMPARE(load(QStringLiteral("./sub/../image.png")), QByteArray("image"));
    QVERIFY(load(QStringLiteral("../outside.png")).isEmpty());
    QVERIFY(load(QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("outside.png"))).toString()).isEmpty());
    QVERIFY(load(QStringLiteral("link.png")).isEmpty());
    QVERIFY(load(QStringLiteral(".")).isEmpty());
    QVERIFY(load(QStringLiteral("https://example.org/image.png")).isEmpty());
}

void PartTest::noImagesWithoutLocalFile()
{
    QFile file(m_dir.filePath(QStringLiteral("image.png")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("image");
    file.close();
    stream("Text.\n", QUrl(QStringLiteral("https://example.org/index.rst")));
    const QVariant resource = view()->document()->resource(QTextDocument::ImageResource, QUrl::fromLocalFile(file.fileName()));
    QCOMPARE(resource.userType(), QMetaType::QImage);
}

void PartTest::showsProblems()
{
    const QUrl url = QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("problems.rst")));
    auto *messageWidget = m_part->widget()->findChild<KMessageWidget *>();
    QVERIFY(messageWidget);

    stream("Fine.\n", url);
    QVERIFY(messageWidget->isHidden());

    // In the Sphinx dialect, the page itself does not show them.
    stream(".. raw:: html\n\n   <b>x</b>\n\n.. include:: ../a.rst\n", url);
    QVERIFY(!messageWidget->isHidden());
    QCOMPARE(messageWidget->messageType(), KMessageWidget::Error);
    QVERIFY(messageWidget->text().contains(QLatin1String("Line 1: &quot;raw&quot; directive disabled.")));
    QVERIFY(messageWidget->text().contains(QLatin1String("Line 5: Problems with &quot;include&quot;")));
    QCOMPARE(messageWidget->textFormat(), Qt::RichText);

    QByteArray many;
    for (int i = 0; i < 5; ++i) {
        many += ".. raw:: html\n\n   x\n\n";
    }
    stream(many, url);
    QCOMPARE(messageWidget->messageType(), KMessageWidget::Warning);
    QVERIFY(messageWidget->text().contains(QLatin1String("and 2 more problems")));

    stream("Fine again.\n", url);
    QVERIFY(messageWidget->isHidden());
}

void PartTest::settingsRerender()
{
    QVERIFY(QDir(m_dir.path()).mkpath(QStringLiteral("settings")));
    QFile part(m_dir.filePath(QStringLiteral("settings/part.rst")));
    QVERIFY(part.open(QIODevice::WriteOnly));
    part.write("Included.\n");
    part.close();
    stream(".. versionadded:: 1.2\n\n.. include:: part.rst\n", QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("settings/index.rst"))));
    QVERIFY(view()->toPlainText().contains(QLatin1String("Added in version 1.2")));
    QVERIFY(view()->toPlainText().contains(QLatin1String("Included.")));

    QAction *sphinx = m_part->actionCollection()->action(QStringLiteral("rstx_sphinx"));
    QAction *fileInsertion = m_part->actionCollection()->action(QStringLiteral("rstx_file_insertion"));
    QVERIFY(sphinx && sphinx->isChecked());
    QVERIFY(fileInsertion && fileInsertion->isChecked());

    sphinx->trigger();
    QVERIFY(view()->toPlainText().contains(QLatin1String("Unknown directive type")));
    fileInsertion->trigger();
    QVERIFY(!view()->toPlainText().contains(QLatin1String("Included.")));

    // A new part reads the settings.
    m_part.reset();
    load({});
    QVERIFY(!m_part->actionCollection()->action(QStringLiteral("rstx_sphinx"))->isChecked());
    QVERIFY(!m_part->actionCollection()->action(QStringLiteral("rstx_file_insertion"))->isChecked());
}

void PartTest::coloursCode()
{
    stream(".. code:: python\n\n   x = 1  # comment\n", QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("code.rst"))));
    QTextCursor cursor = view()->document()->find(QStringLiteral("# comment"));
    QVERIFY(!cursor.isNull());
    // The format at a cursor is that of the character before it.
    cursor.setPosition(cursor.selectionEnd());
    const QTextCharFormat format = cursor.charFormat();
    QVERIFY(format.hasProperty(QTextFormat::ForegroundBrush));
    QVERIFY(format.foreground().color() != view()->palette().color(QPalette::Text));
}

void PartTest::findsText()
{
    QAction *find = m_part->actionCollection()->action(QStringLiteral("edit_find"));
    QAction *findNext = m_part->actionCollection()->action(QStringLiteral("edit_find_next"));
    QVERIFY(find && findNext);
    QVERIFY(!find->isEnabled());

    stream("Alpha beta *alpha* gamma.\n", QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("find.rst"))));
    QVERIFY(find->isEnabled());
    find->trigger();
    auto *edit = m_part->widget()->findChild<QLineEdit *>();
    QVERIFY(edit && edit->isVisible());

    // Incremental, from the start, without case.
    QTest::keyClicks(edit, QStringLiteral("alph"));
    QCOMPARE(view()->textCursor().selectionStart(), 0);
    QTest::keyClicks(edit, QStringLiteral("a"));
    QCOMPARE(view()->textCursor().selectionStart(), 0);
    QCOMPARE(view()->textCursor().selectedText(), QStringLiteral("Alpha"));
    findNext->trigger();
    QCOMPARE(view()->textCursor().selectionStart(), 11);
    // Wraps around.
    findNext->trigger();
    QCOMPARE(view()->textCursor().selectionStart(), 0);
}

QTEST_MAIN(PartTest)

#include "parttest.moc"
