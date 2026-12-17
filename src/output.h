#ifndef FIRESHOT_OUTPUT_H
#define FIRESHOT_OUTPUT_H

#include <QByteArray>
#include <QImage>
#include <QString>

// Where a finished capture goes: a file, the clipboard, or standard output.
namespace Output {

// ~/Pictures/Screenshots when that folder exists, otherwise ~/Pictures.
QString defaultDirectory();

// Strips text metadata and converts hardware-specific ICC profiles to sRGB.
QImage sanitizeForExport(const QImage& image);

// Ensures directory exists as a non-symlink owned by the current user with 0700 perms.
bool ensurePrivateDirectory(const QString& dirPath, QString* error = nullptr);

// Atomically creates a new file with 0600 permissions (O_CREAT|O_EXCL|O_NOFOLLOW)
// and writes bytes. Never follows symlinks or overwrites existing files.
bool writePrivateBytes(const QString& path, const QByteArray& bytes, QString* error = nullptr);

// Resolves a user-supplied path to a file that does not exist yet: a
// directory gets an automatic name; a file name is kept and numbered when it
// is already taken, so nothing is overwritten. Returns an empty string and
// sets error when the directory does not exist.
QString targetFilePath(const QString& path, QString* error);

// Atomically resolves a non-existing path and writes a sanitized PNG with 0600
// permissions (eliminating TOCTOU races between path lookup and file open).
// Returns the written file path, or empty string on error.
QString writeUniquePng(const QImage& image, const QString& requestedPath, QString* error);

bool writeToPath(const QImage& image, const QString& path, QString* error);
bool copyToClipboard(const QImage& image, QString* error);
bool writePngToStdout(const QImage& image, QString* error);

}
#endif
