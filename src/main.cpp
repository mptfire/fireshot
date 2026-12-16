#include "cli.h"

#include <QApplication>
#include <QCoreApplication>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("fireshot"));
    QCoreApplication::setApplicationName(QStringLiteral("Fireshot"));
    QCoreApplication::setApplicationVersion(QStringLiteral(FIRESHOT_VERSION));
    // The countdown badge may be the only window. Its closing must not end the
    // process before the capture is taken.
    app.setQuitOnLastWindowClosed(false);
    return cli::run(app, app.arguments());
}
