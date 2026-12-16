#ifndef FIRESHOT_OUTPUT_H
#define FIRESHOT_OUTPUT_H

#include <QImage>
#include <QString>

// Where a finished capture goes: a file, the clipboard, or standard output.
namespace Output {

// ~/Pictures/Screenshots when that folder exists, otherwise ~/Pictures.
QString defaultDirectory();

// Resolves a user-supplied path to a file that does not exist yet: a
// directory gets an automatic name; a file name is kept and numbered when it
// is already taken, so nothing is overwritten. Returns an empty string and
// sets error when the directory does not exist.
QString targetFilePath(const QString& path, QString* error);

bool writeToPath(const QImage& image, const QString& path, QString* error);
bool copyToClipboard(const QImage& image, QString* error);
bool writePngToStdout(const QImage& image, QString* error);

}
#endif
