/*
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include "rstxstylesheet.h"

// KF
#include <KColorScheme>
// Qt
#include <QColor>
#include <QPalette>

namespace RstxStyleSheet
{

/// @p a with @p ratio of @p b mixed in.
static QColor mix(const QColor &a, const QColor &b, qreal ratio)
{
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * ratio,
                            a.greenF() + (b.greenF() - a.greenF()) * ratio,
                            a.blueF() + (b.blueF() - a.blueF()) * ratio);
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
               "code, kbd, pre { font-family: monospace; }\n"
               "span.problematic, p.system-message-title { color: %4; }\n"
               "div.line-block div.line-block { margin-left: 24px; }\n"
               "p.attribution { margin-left: 24px; }\n"
               "table.footnote, table.citation { margin-top: 2px; margin-bottom: 2px; }\n")
        .arg(border, box, code, negativeBorder, negativeBox, informationBorder, informationBox);
}

}
