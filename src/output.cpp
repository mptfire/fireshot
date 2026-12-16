#include "output.h"

#include <QBuffer>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QClipboard>
#include <QStandardPaths>

#include <cstddef>
#include <cstdio>

namespace {

QString automaticFileName()
{
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd_HH-mm-ss"));
    return QStringLiteral("fireshot_%1.png").arg(stamp);
}

void setError(QString* error, const QString& text)
{
    if (error) {
        *error = text;
    }
}

} // namespace

namespace Output {

QString defaultDirectory()
{
    const QString pictures = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    const QString screenshots = pictures + QStringLiteral("/Screenshots");
    return QFileInfo::exists(screenshots) ? screenshots : pictures;
}

QString targetFilePath(const QString& path, QString* error)
{
    const QFileInfo info(path);
    QString directory = info.absolutePath();
    QString name = info.fileName();
    if (info.isDir()) {
        directory = info.absoluteFilePath();
        name = automaticFileName();
    }
    if (!QFileInfo(directory).isDir()) {
        setError(error, QStringLiteral("%1 is not a directory.").arg(directory));
        return QString();
    }
    if (!name.contains(QLatin1Char('.'))) {
        name += QStringLiteral(".png");
    }

    const int dot = name.lastIndexOf(QLatin1Char('.'));
    const QString base = name.left(dot);
    const QString suffix = name.mid(dot);
    QString candidate = QDir(directory).filePath(name);
    for (int taken = 1; QFileInfo::exists(candidate); ++taken) {
        candidate = QDir(directory).filePath(QStringLiteral("%1-%2%3").arg(base).arg(taken).arg(suffix));
    }
    return candidate;
}

bool writeToPath(const QImage& image, const QString& path, QString* error)
{
    if (image.save(path, "PNG")) {
        return true;
    }
    setError(error, QStringLiteral("Could not write %1.").arg(path));
    return false;
}

bool copyToClipboard(const QImage& image, QString* error)
{
    QClipboard* clipboard = QGuiApplication::clipboard();
    if (!clipboard) {
        setError(error, QStringLiteral("There is no clipboard."));
        return false;
    }
    clipboard->setImage(image);
    return true;
}

bool writePngToStdout(const QImage& image, QString* error)
{
    QBuffer buffer;
    buffer.open(QIODevice::WriteOnly);
    if (!image.save(&buffer, "PNG")) {
        setError(error, QStringLiteral("Could not encode the capture as PNG."));
        return false;
    }
    const QByteArray bytes = buffer.data();
    const std::size_t written =
      std::fwrite(bytes.constData(), 1, std::size_t(bytes.size()), stdout);
    if (written != std::size_t(bytes.size())) {
        setError(error, QStringLiteral("Could not write the capture to standard output."));
        return false;
    }
    std::fflush(stdout);
    return true;
}

} // namespace Output
