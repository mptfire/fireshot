#include "cli.h"

#include <QApplication>
#include <QCoreApplication>
#include <QIcon>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("fireshot"));
    QCoreApplication::setApplicationName(QStringLiteral("Fireshot"));
    QCoreApplication::setApplicationVersion(QStringLiteral(FIRESHOT_VERSION));

    QIcon icon;
    for (const int size : { 16, 24, 32, 48, 64, 128, 256 }) {
        icon.addFile(QStringLiteral(":/icons/hicolor/%1x%1/apps/org.fireshot.Fireshot.png")
                       .arg(size),
                     QSize(size, size));
    }
    app.setWindowIcon(icon);

    // The countdown badge may be the only window. Its closing must not end the
    // process before the capture is taken.
    app.setQuitOnLastWindowClosed(false);
    return cli::run(app, app.arguments());
}
