#include "output.h"

#include <QBuffer>
#include <QClipboard>
#include <QColorSpace>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageWriter>
#include <QPainter>
#include <QStandardPaths>

#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <cstring>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {

constexpr int MaxUniqueAttempts = 10000;

QString automaticFileName()
{
    const QString stamp =
      QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd_HH-mm-ss"));
    return QStringLiteral("fireshot_%1.png").arg(stamp);
}

void setError(QString* error, const QString& text)
{
    if (error) {
        *error = text;
    }
}

bool splitRequestedPath(const QString& path,
                        QString* directory,
                        QString* base,
                        QString* suffix,
                        QString* error)
{
    if (path.trimmed().isEmpty()) {
        setError(error, QStringLiteral("Output path must not be empty."));
        return false;
    }

    const QFileInfo info(path);
    QString dir = info.absolutePath();
    QString name = info.fileName();
    if (info.isDir()) {
        dir = info.absoluteFilePath();
        name = automaticFileName();
    }
    if (!QFileInfo(dir).isDir()) {
        setError(error, QStringLiteral("%1 is not a directory.").arg(dir));
        return false;
    }
    if (name.isEmpty() || name == QLatin1String(".") || name == QLatin1String("..")) {
        name = automaticFileName();
    }

    const int dot = name.lastIndexOf(QLatin1Char('.'));
    if (dot <= 0) {
        name += QStringLiteral(".png");
    }

    const int extDot = name.lastIndexOf(QLatin1Char('.'));
    *directory = dir;
    *base = name.left(extDot);
    *suffix = name.mid(extDot);
    return true;
}

QByteArray encodeSanitizedPng(const QImage& image, QString* error)
{
    const QImage clean = Output::sanitizeForExport(image);
    if (clean.isNull()) {
        setError(error, QStringLiteral("Cannot encode an empty image."));
        return QByteArray();
    }
    QByteArray bytes;
    QBuffer buffer(&bytes);
    if (!buffer.open(QIODevice::WriteOnly)) {
        setError(error, QStringLiteral("Could not open PNG encoding buffer."));
        return QByteArray();
    }
    QImageWriter writer(&buffer, "PNG");
    if (!writer.write(clean)) {
        setError(error, QStringLiteral("Could not encode the capture as PNG."));
        return QByteArray();
    }
    buffer.close();
    return bytes;
}

bool createExclusivePrivateFile(const QString& path,
                                const QByteArray& bytes,
                                int* outErrno,
                                QString* error)
{
    const QByteArray nativePath = QFile::encodeName(path);
    const int fd =
      ::open(nativePath.constData(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd < 0) {
        if (outErrno) {
            *outErrno = errno;
        }
        setError(error,
                 QStringLiteral("Could not create %1: %2.")
                   .arg(path, QString::fromLocal8Bit(std::strerror(errno))));
        return false;
    }

    // Explicitly enforce 0600 on the fd regardless of process umask.
    (void)::fchmod(fd, 0600);

    QFile file;
    if (!file.open(fd, QIODevice::WriteOnly, QFileDevice::AutoCloseHandle)) {
        ::close(fd);
        ::unlink(nativePath.constData());
        setError(error, QStringLiteral("Could not open %1 for writing.").arg(path));
        return false;
    }

    const qint64 written = file.write(bytes);
    const bool flushed = file.flush();
    file.close();
    if (written != bytes.size() || !flushed) {
        ::unlink(nativePath.constData());
        setError(error, QStringLiteral("Could not write %1.").arg(path));
        return false;
    }
    return true;
}

} // namespace

namespace Output {

QString defaultDirectory()
{
    const QString pictures = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    const QString screenshots = pictures + QStringLiteral("/Screenshots");
    return QFileInfo::exists(screenshots) ? screenshots : pictures;
}

QImage sanitizeForExport(const QImage& image)
{
    if (image.isNull()) {
        return QImage();
    }
    // Work on a DPR-1 copy: QPainter::drawImage honours the source image's
    // device pixel ratio, so a HiDPI capture would be drawn scaled/clipped.
    QImage source = image;
    source.setDevicePixelRatio(1.0);
    // Convert the colour space on the source pixels before copying, so a
    // wide-gamut capture keeps its colours after the ICC profile is dropped.
    if (source.colorSpace().isValid() && source.colorSpace() != QColorSpace::SRgb) {
        source.convertToColorSpace(QColorSpace::SRgb);
    }
    // QPainter cannot paint onto indexed or 1-bit formats; convert them first so
    // the copy can never silently come out transparent.
    switch (source.format()) {
    case QImage::Format_Indexed8:
    case QImage::Format_Mono:
    case QImage::Format_MonoLSB:
        source = source.convertToFormat(source.hasAlphaChannel()
                                          ? QImage::Format_ARGB32
                                          : QImage::Format_RGB32);
        break;
    default:
        break;
    }

    // A freshly allocated buffer filled by QPainter (Source composition) keeps
    // the pixels exactly but carries none of the source's tEXt/iTXt metadata
    // (QImage::setText(key, "") does not remove keys in Qt 6.11).
    QImage clean(source.size(), source.format());
    if (clean.isNull()) {
        return QImage();
    }
    clean.fill(Qt::transparent);
    QPainter painter(&clean);
    painter.setCompositionMode(QPainter::CompositionMode_Source);
    painter.drawImage(0, 0, source);
    painter.end();
    clean.setDevicePixelRatio(1.0);
    return clean;
}

bool ensurePrivateDirectory(const QString& dirPath, QString* error)
{
    if (dirPath.isEmpty()) {
        setError(error, QStringLiteral("Directory path is empty."));
        return false;
    }
    const QFileInfo info(dirPath);
    const QString parentPath = info.absolutePath();
    if (!parentPath.isEmpty() && !QDir().mkpath(parentPath)) {
        setError(error, QStringLiteral("Could not create parent directory %1.").arg(parentPath));
        return false;
    }

    const QByteArray native = QFile::encodeName(info.absoluteFilePath());
    if (::mkdir(native.constData(), 0700) != 0 && errno != EEXIST) {
        setError(error,
                 QStringLiteral("Could not create directory %1: %2.")
                   .arg(dirPath, QString::fromLocal8Bit(std::strerror(errno))));
        return false;
    }

    struct stat st{};
    if (::lstat(native.constData(), &st) != 0 || !S_ISDIR(st.st_mode) || st.st_uid != ::geteuid()) {
        setError(error, QStringLiteral("%1 is not a private user-owned directory.").arg(dirPath));
        return false;
    }
    if ((st.st_mode & 0777) != 0700 && ::chmod(native.constData(), 0700) != 0) {
        setError(error, QStringLiteral("Could not restrict permissions on %1.").arg(dirPath));
        return false;
    }
    return true;
}

bool writePrivateBytes(const QString& path, const QByteArray& bytes, QString* error)
{
    int err = 0;
    return createExclusivePrivateFile(path, bytes, &err, error);
}

QString targetFilePath(const QString& path, QString* error)
{
    QString directory;
    QString base;
    QString suffix;
    if (!splitRequestedPath(path, &directory, &base, &suffix, error)) {
        return QString();
    }

    QString candidate = QDir(directory).filePath(base + suffix);
    for (int taken = 1; QFileInfo::exists(candidate) && taken <= MaxUniqueAttempts; ++taken) {
        candidate =
          QDir(directory).filePath(QStringLiteral("%1-%2%3").arg(base).arg(taken).arg(suffix));
    }
    if (QFileInfo::exists(candidate)) {
        setError(error, QStringLiteral("Could not find an unused file name in %1.").arg(directory));
        return QString();
    }
    return candidate;
}

QString writeUniquePng(const QImage& image, const QString& requestedPath, QString* error)
{
    QString directory;
    QString base;
    QString suffix;
    if (!splitRequestedPath(requestedPath, &directory, &base, &suffix, error)) {
        return QString();
    }

    const QByteArray bytes = encodeSanitizedPng(image, error);
    if (bytes.isEmpty()) {
        return QString();
    }

    const QDir dir(directory);
    for (int taken = 0; taken <= MaxUniqueAttempts; ++taken) {
        const QString name = taken == 0 ? (base + suffix)
                                        : QStringLiteral("%1-%2%3").arg(base).arg(taken).arg(suffix);
        const QString candidate = dir.filePath(name);
        int err = 0;
        if (createExclusivePrivateFile(candidate, bytes, &err, error)) {
            return candidate;
        }
        if (err != EEXIST) {
            return QString();
        }
    }
    setError(error, QStringLiteral("Could not find an unused file name in %1.").arg(directory));
    return QString();
}

bool writeToPath(const QImage& image, const QString& path, QString* error)
{
    const QByteArray bytes = encodeSanitizedPng(image, error);
    if (bytes.isEmpty()) {
        return false;
    }
    return writePrivateBytes(path, bytes, error);
}

bool copyToClipboard(const QImage& image, QString* error)
{
    QClipboard* clipboard = QGuiApplication::clipboard();
    if (!clipboard) {
        setError(error, QStringLiteral("There is no clipboard."));
        return false;
    }
    clipboard->setImage(sanitizeForExport(image));
    return true;
}

bool writePngToStdout(const QImage& image, QString* error)
{
    const QByteArray bytes = encodeSanitizedPng(image, error);
    if (bytes.isEmpty()) {
        return false;
    }
    const std::size_t written =
      std::fwrite(bytes.constData(), 1, std::size_t(bytes.size()), stdout);
    if (written != std::size_t(bytes.size()) || std::fflush(stdout) != 0 || std::ferror(stdout)) {
        setError(error, QStringLiteral("Could not write the capture to standard output."));
        return false;
    }
    return true;
}

} // namespace Output
