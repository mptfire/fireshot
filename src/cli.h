#ifndef FIRESHOT_CLI_H
#define FIRESHOT_CLI_H

#include <QStringList>

class QApplication;

namespace cli {

// Parses the command line and runs the requested capture. Returns the process
// exit code: 0 success, 1 usage error, 2 capture failed, 3 cancelled by the
// user.
int run(QApplication& app, const QStringList& arguments);

}
#endif
