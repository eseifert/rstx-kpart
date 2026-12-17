/*
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include "rstxstylesheet.h"

// KF
#include <KColorScheme>
#include <KSyntaxHighlighting/Definition>
#include <KSyntaxHighlighting/Repository>
#include <KSyntaxHighlighting/Theme>
// Qt
#include <QColor>
#include <QPalette>
#include <QStringList>

using KSyntaxHighlighting::Theme;

namespace RstxStyleSheet
{

/// @p a with @p ratio of @p b mixed in.
static QColor mix(const QColor &a, const QColor &b, qreal ratio)
{
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * ratio,
                            a.greenF() + (b.greenF() - a.greenF()) * ratio,
                            a.blueF() + (b.blueF() - a.blueF()) * ratio);
}

/// The classes of Pygments' token types (as rstx writes them with short
/// class names, docutils' syntax_highlight short) and the styles of Kate's
/// colour themes they take.
struct TokenStyle {
    const char *classes;
    Theme::TextStyle style;
};
static const TokenStyle tokenStyles[] = {
    {"k kd kp kr ow gp", Theme::Keyword},
    {"kc no l", Theme::Constant},
    {"kn nn", Theme::Import},
    {"kt nc ne", Theme::DataType},
    {"na nd nl", Theme::Attribute},
    {"nb bp", Theme::BuiltIn},
    {"nf fm", Theme::Function},
    {"nt", Theme::Keyword},
    {"nv vc vg vi vm py", Theme::Variable},
    {"ni se esc", Theme::SpecialChar},
    {"s sa sb dl s2 sh sx s1 ld", Theme::String},
    {"sc", Theme::Char},
    {"sd", Theme::Documentation},
    {"si sr ss", Theme::SpecialString},
    {"m mi il", Theme::DecVal},
    {"mb mh mo", Theme::BaseN},
    {"mf", Theme::Float},
    {"o", Theme::Operator},
    {"c ch cm c1 cs go", Theme::Comment},
    {"cp cpf", Theme::Preprocessor},
    {"err gr gt", Theme::Error},
};

/// The selector of the tokens of class @p name: in code as docutils' HTML
/// writes it (`pre.code`, the code role's `code.code`) and as Sphinx's
/// does (`div.highlight pre`, rstx's Sphinx dialect).
static QString codeSelector(const QString &name)
{
    return QStringLiteral(".code span.%1, .highlight span.%1").arg(name);
}

/// The rules for the tokens of highlighted code, in the colours of Kate's
/// theme for @p palette (Breeze Light or Dark, as in the editor).
static QString codeRules(const QPalette &palette)
{
    const KSyntaxHighlighting::Repository repository;
    const Theme theme = repository.themeForPalette(palette);
    QString rules;
    for (const TokenStyle &token : tokenStyles) {
        QStringList declarations;
        if (const QRgb color = theme.textColor(token.style)) {
            declarations.append(QStringLiteral("color: %1;").arg(QColor(color).name()));
        }
        if (theme.isBold(token.style)) {
            declarations.append(QStringLiteral("font-weight: bold;"));
        }
        if (theme.isItalic(token.style)) {
            declarations.append(QStringLiteral("font-style: italic;"));
        }
        if (theme.isUnderline(token.style)) {
            declarations.append(QStringLiteral("text-decoration: underline;"));
        }
        if (declarations.isEmpty()) {
            continue;
        }
        QStringList selectors;
        for (const QString &name : QString::fromLatin1(token.classes).split(QLatin1Char(' '))) {
            selectors.append(codeSelector(name));
        }
        rules += selectors.join(QLatin1String(", ")) + QLatin1String(" { ") + declarations.join(QLatin1Char(' ')) + QLatin1String(" }\n");
    }
    // Kate's themes have no styles for diffs and markup.
    const KColorScheme scheme(QPalette::Active, KColorScheme::View);
    rules += QStringLiteral("%1 { color: %2; }\n%3 { color: %4; }\n%5 { font-style: italic; }\n%6, %7, %8 { font-weight: bold; }\n")
                 .arg(codeSelector(QStringLiteral("gd")),
                      scheme.foreground(KColorScheme::NegativeText).color().name(),
                      codeSelector(QStringLiteral("gi")),
                      scheme.foreground(KColorScheme::PositiveText).color().name(),
                      codeSelector(QStringLiteral("ge")),
                      codeSelector(QStringLiteral("gs")),
                      codeSelector(QStringLiteral("gh")),
                      codeSelector(QStringLiteral("gu")));
    return rules;
}

QString forPalette(const QPalette &palette)
{
    const KColorScheme scheme(QPalette::Active, KColorScheme::View);
    const QColor base = palette.color(QPalette::Base);
    const QColor text = palette.color(QPalette::Text);
    const QColor information = scheme.foreground(KColorScheme::ActiveText).color();
    const QColor negative = scheme.foreground(KColorScheme::NegativeText).color();

    const QString border = mix(base, text, 0.4).name();
    const QString box = mix(base, text, 0.05).name();
    const QString code = mix(base, text, 0.07).name();
    const QString informationBorder = information.name();
    const QString informationBox = mix(base, information, 0.12).name();
    const QString negativeBorder = negative.name();
    const QString negativeBox = mix(base, negative, 0.12).name();

    // The rules of rstx's QT_CSS, in its order; only the colours differ.
    // rstx 0.4.1 tints the <pre> of code, later versions a padded table
    // around it: both have a rule. Then those of highlighted code, which
    // QT_CSS leaves to the page.
    return QStringLiteral(
               "table { margin-top: 12px; margin-bottom: 12px; border-color: %1; }\n"
               "p.admonition-title, p.topic-title, p.sidebar-title, p.rubric, p.system-message-title { font-weight: bold; }\n"
               "p.sidebar-subtitle { font-style: italic; }\n"
               "p.rubric { font-size: large; }\n"
               "table.admonition, table.topic, table.sidebar, table.system-message {\n"
               "  border-color: %1; border-style: solid; background-color: %2; margin-top: 12px; margin-bottom: 12px; }\n"
               "ul.simple li p, ol.simple li p, ul.simple > li > p, ol.simple > li > p { margin-top: 0px; margin-bottom: 0px; }\n"
               "div.line-block { margin-top: 12px; margin-bottom: 12px; }\n"
               "div.line-block div.line-block { margin-top: 0px; margin-bottom: 0px; }\n"
               "a.toc-backref { text-decoration: none; }\n"
               "table.attention, table.caution, table.danger, table.error, table.warning, table.system-message {\n"
               "  border-color: %4; background-color: %5; }\n"
               "table.note, table.hint, table.tip, table.important, table.seealso { border-color: %6; background-color: %7; }\n"
               "th.field-name, th.option, table.docinfo th { padding-right: 12px; }\n"
               "pre.literal-block, pre.doctest-block, pre.code, pre.math, div.highlight pre { background-color: %3; }\n"
               "table.literal-block, table.doctest-block, table.code, table.math, div.highlight table {\n"
               "  background-color: %3; margin-top: 12px; margin-bottom: 0px; }\n"
               "div.highlight { margin-top: 12px; }\n"
               "div.highlight table { margin-top: 0px; }\n"
               "code, kbd, pre { font-family: monospace; }\n"
               "span.problematic, p.system-message-title { color: %4; }\n"
               "div.line-block div.line-block { margin-left: 24px; }\n"
               "p.attribution { margin-left: 24px; }\n"
               "table.footnote, table.citation { margin-top: 2px; margin-bottom: 2px; }\n")
        .arg(border, box, code, negativeBorder, negativeBox, informationBorder, informationBox)
        + codeRules(palette);
}

}
