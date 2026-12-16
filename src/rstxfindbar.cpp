/*
    SPDX-FileCopyrightText: 2017, 2020 Friedrich W. H. Kossebau <kossebau@kde.org>
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include "rstxfindbar.h"

// KF
#include <KLocalizedString>
// Qt
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QTextBrowser>
#include <QToolButton>

static QToolButton *toolButton(const QString &iconName, const QString &toolTip, QWidget *parent)
{
    auto *button = new QToolButton(parent);
    button->setIcon(QIcon::fromTheme(iconName));
    button->setToolTip(toolTip);
    button->setAutoRaise(true);
    return button;
}

RstxFindBar::RstxFindBar(QTextBrowser *view, QWidget *parent)
    : QWidget(parent)
    , m_view(view)
    , m_textEdit(new QLineEdit(this))
    , m_matchCaseButton(toolButton(QStringLiteral("format-text-superscript"), i18nc("@info:tooltip", "Match case sensitive"), this))
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    auto *hideButton = toolButton(QStringLiteral("dialog-close"), i18nc("@info:tooltip", "Close the find bar"), this);
    auto *label = new QLabel(i18nc("@label:textbox", "Find:"), this);
    label->setBuddy(m_textEdit);
    m_textEdit->setClearButtonEnabled(true);
    auto *nextButton = toolButton(QStringLiteral("go-down-search"), i18nc("@info:tooltip", "Jump to next match"), this);
    auto *previousButton = toolButton(QStringLiteral("go-up-search"), i18nc("@info:tooltip", "Jump to previous match"), this);
    m_matchCaseButton->setCheckable(true);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, layout->contentsMargins().top(), 0, 0);
    for (QWidget *widget : {static_cast<QWidget *>(hideButton), static_cast<QWidget *>(label)}) {
        layout->addWidget(widget);
    }
    layout->addWidget(m_textEdit);
    for (QToolButton *button : {nextButton, previousButton, m_matchCaseButton}) {
        layout->addWidget(button);
    }

    connect(hideButton, &QToolButton::clicked, this, &RstxFindBar::hide);
    // Typing keeps the current match if it still matches.
    connect(m_textEdit, &QLineEdit::textEdited, this, [this] {
        search({});
    });
    connect(m_matchCaseButton, &QToolButton::toggled, this, [this] {
        search({});
    });
    connect(m_textEdit, &QLineEdit::returnPressed, this, &RstxFindBar::searchNext);
    connect(nextButton, &QToolButton::clicked, this, &RstxFindBar::searchNext);
    connect(previousButton, &QToolButton::clicked, this, &RstxFindBar::searchPrevious);
}

void RstxFindBar::startSearch()
{
    // Search for the selected text, if any, or else the text of last time.
    const QString selectedText = m_view->textCursor().selectedText();
    if (!selectedText.isEmpty()) {
        m_textEdit->setText(selectedText);
    }
    show();
    m_textEdit->selectAll();
    m_textEdit->setFocus();
}

void RstxFindBar::searchNext()
{
    if (m_textEdit->text().isEmpty()) {
        startSearch();
        return;
    }
    // The match after the current one.
    QTextCursor cursor = m_view->textCursor();
    cursor.setPosition(cursor.selectionEnd());
    m_view->setTextCursor(cursor);
    search({});
}

void RstxFindBar::searchPrevious()
{
    if (m_textEdit->text().isEmpty()) {
        startSearch();
        return;
    }
    search(QTextDocument::FindBackward);
}

void RstxFindBar::search(QTextDocument::FindFlags flags)
{
    if (m_matchCaseButton->isChecked()) {
        flags |= QTextDocument::FindCaseSensitively;
    }
    // From the start of the current match, so that it stays if it matches.
    if (!flags.testFlag(QTextDocument::FindBackward)) {
        QTextCursor cursor = m_view->textCursor();
        cursor.setPosition(cursor.selectionStart());
        m_view->setTextCursor(cursor);
    }
    if (m_view->find(m_textEdit->text(), flags)) {
        return;
    }
    // Wraps around.
    QTextCursor cursor(m_view->document());
    cursor.movePosition(flags.testFlag(QTextDocument::FindBackward) ? QTextCursor::End : QTextCursor::Start);
    m_view->setTextCursor(cursor);
    m_view->find(m_textEdit->text(), flags);
}

void RstxFindBar::hideEvent(QHideEvent *event)
{
    // Ends the search: drops the selection of the last match.
    m_view->find(QString());
    QWidget::hideEvent(event);
}

#include "moc_rstxfindbar.cpp"
