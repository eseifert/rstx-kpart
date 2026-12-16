/*
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#ifndef RSTXDOCUMENT_H
#define RSTXDOCUMENT_H

// Qt
#include <QTextDocument>

/**
 * The rendered page. It loads images and other resources only from
 * regular files below one directory, the document's: a document may name
 * any file, such as ../../.ssh/id_rsa or /etc/passwd.
 */
class RstxDocument : public QTextDocument
{
    Q_OBJECT

public:
    explicit RstxDocument(QObject *parent);

    /// Lets the page load the files below @p directory (empty: none).
    void setResourceRoot(const QString &directory);

protected:
    QVariant loadResource(int type, const QUrl &name) override;

private:
    /// Canonical, without a trailing slash; empty if none.
    QString m_resourceRoot;
};

#endif
