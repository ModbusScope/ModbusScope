
#include "util.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QTextDocument>

/* For Markdown rendering
<span style="display:inline-block; width:20px; height:20px; background: rgb(0, 0, 0);"></span>
<span style="display:inline-block; width:20px; height:20px; background: rgb(0, 0, 255);"></span>
<span style="display:inline-block; width:20px; height:20px; background: rgb(0, 255, 255);"></span>
<span style="display:inline-block; width:20px; height:20px; background: rgb(0, 255, 0);"></span>
<span style="display:inline-block; width:20px; height:20px; background: rgba(255, 40, 40, 1);"></span>
<span style="display:inline-block; width:20px; height:20px; background: rgb(128, 0, 128);"></span>
<span style="display:inline-block; width:20px; height:20px; background: rgba(112, 49, 3, 1);"></span>
<span style="display:inline-block; width:20px; height:20px; background: rgba(250, 2, 134, 1);"></span>
<span style="display:inline-block; width:20px; height:20px; background: rgba(45, 126, 184, 1);"></span>
<span style="display:inline-block; width:20px; height:20px; background: rgba(0, 170, 74, 1);"></span>
<span style="display:inline-block; width:20px; height:20px; background: rgb(220, 220, 0);"></span>
<span style="display:inline-block; width:20px; height:20px; background: rgb(255, 165, 0);"></span>
*/

// clang-format off
const QList<QColor> Util::cColorlist = QList<QColor>() << QColor(0, 0, 0)
                                                       << QColor(0, 0, 255)
                                                       << QColor(0, 255, 255)
                                                       << QColor(0, 255, 0)
                                                       << QColor(255, 40, 40)
                                                       << QColor(128, 0, 128)
                                                       << QColor(112, 49, 3)
                                                       << QColor(250, 2, 134)
                                                       << QColor(45, 126, 184)
                                                       << QColor(0, 170, 74)
                                                       << QColor(220, 220, 0)
                                                       << QColor(255, 165, 0);
// clang-format on
//! \brief Find the bundled demo data file.
//! \param appDir Directory of the application executable.
//! \return Path of the demo file, or an empty string if it is not present.
QString Util::findDemoFile(const QString& appDir)
{
    const QStringList candidates = { QDir(appDir).filePath("demo.csv"),
                                     QDir(appDir).filePath("../share/modbusscope/demo.csv") };

    for (const QString& candidate : candidates)
    {
        if (QFileInfo::exists(candidate))
        {
            return QFileInfo(candidate).canonicalFilePath();
        }
    }

    return QString();
}

/*!
 * \brief Find the license file of a bundled adapter.
 *
 * The file is looked up in \c licenses/<id>adapter/ next to the application, or in
 * \c ../share/doc/modbusscope/licenses/<id>adapter/ for a Linux install layout. The directory name is the
 * adapter binary name without extension, the same convention AdapterDiscovery uses to derive the id.
 * \param appDir Directory of the application executable.
 * \param adapterId Adapter id, e.g. \c "modbus".
 * \return Path of the license file, or an empty string if it is not present.
 */
QString Util::findAdapterLicenseFile(const QString& appDir, const QString& adapterId)
{
    static const QRegularExpression cAdapterIdRegex(QStringLiteral("^[A-Za-z0-9_-]+$"));
    if (!cAdapterIdRegex.match(adapterId).hasMatch())
    {
        return QString();
    }

    const QString adapterDir = QString("%1adapter").arg(adapterId);
    const QStringList roots = { QDir(appDir).filePath("licenses"),
                                QDir(appDir).filePath("../share/doc/modbusscope/licenses") };
    const QStringList fileNames = { "LICENSE", "LICENSE.md" };

    for (const QString& root : roots)
    {
        for (const QString& fileName : fileNames)
        {
            const QString candidate = QDir(root).filePath(adapterDir + "/" + fileName);
            if (QFileInfo::exists(candidate))
            {
                return QFileInfo(candidate).canonicalFilePath();
            }
        }
    }

    return QString();
}

/*!
 * \brief Read the SPDX license identifier from the start of a license file.
 *
 * Only the first lines of the file are searched for a \c SPDX-License-Identifier: line. The line may be
 * wrapped in an HTML comment. Compound expressions (e.g. \c "MIT OR Apache-2.0") are returned as a whole.
 * \param filePath Path of the license file.
 * \return The license expression, or an empty string if the file has none or cannot be read.
 */
QString Util::spdxLicenseId(const QString& filePath)
{
    static const int cMaxLines = 20;
    static const qint64 cMaxLineLength = 1024;
    static const QRegularExpression cSpdxRegex(QStringLiteral("SPDX-License-Identifier:\\s*(.+?)\\s*(?:-->)?\\s*$"));

    if (filePath.isEmpty())
    {
        return QString();
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        return QString();
    }

    for (int lineIdx = 0; lineIdx < cMaxLines && !file.atEnd(); lineIdx++)
    {
        const QString line = QString::fromUtf8(file.readLine(cMaxLineLength));
        const QRegularExpressionMatch match = cSpdxRegex.match(line);
        if (match.hasMatch())
        {
            return match.captured(1);
        }
    }

    return QString();
}

/*!
 * \brief Returns \a text as a tooltip that Qt shows as plain text.
 *
 * Qt shows a tooltip that looks like rich text as rich text; such text is escaped and marked as
 * rich text, so it is shown literally. Line breaks are kept. Other text is returned unchanged.
 * \param text Text from outside the application, such as an adapter error.
 */
QString Util::plainTextToolTip(const QString& text)
{
    if (!Qt::mightBeRichText(text))
    {
        return text;
    }

    QString escaped = text.toHtmlEscaped();
    escaped.replace('\n', QStringLiteral("<br>"));
    return QStringLiteral("<qt>%1</qt>").arg(escaped);
}
