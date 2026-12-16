/*
    SPDX-FileCopyrightText: 2026 Erich Seifert <dev@erichseifert.de>

    SPDX-License-Identifier: LGPL-2.1-or-later
*/

#include "rstxdocument.h"

// Qt
#include <QFile>
#include <QFileInfo>
#include <QImage>

RstxDocument::RstxDocument(QObject *parent)
    : QTextDocument(parent)
{
}

void RstxDocument::setResourceRoot(const QString &directory)
{
    m_resourceRoot = directory.isEmpty() ? QString() : QFileInfo(directory).canonicalFilePath();
}

QVariant RstxDocument::loadResource(int type, const QUrl &name)
{
    // QTextDocument decodes data: URLs itself, reading nothing.
    if (name.scheme().compare(QLatin1String("data"), Qt::CaseInsensitive) == 0) {
        return QTextDocument::loadResource(type, name);
    }
    // Neither a null QVariant, which would let QTextDocument read the file,
    // nor bytes that are no image, which would let its image handler read
    // it: Qt's own symbol of a missing image.
    const QVariant refused = (type == ImageResource) ? QVariant(QImage(QStringLiteral(":/qt-project.org/styles/commonstyle/images/file-16.png")))
                                                     : QVariant(QByteArray());
    const QUrl url = baseUrl().resolved(name);
    if (m_resourceRoot.isEmpty() || !url.isLocalFile()) {
        return refused;
    }
    // canonicalFilePath resolves symbolic links, so that none leads out.
    const QFileInfo info(QFileInfo(url.toLocalFile()).canonicalFilePath());
    if (!info.isFile() || !info.filePath().startsWith(m_resourceRoot + QLatin1Char('/'))) {
        return refused;
    }
    QFile file(info.filePath());
    if (!file.open(QIODevice::ReadOnly)) {
        return refused;
    }
    return file.readAll();
}

#include "moc_rstxdocument.cpp"
