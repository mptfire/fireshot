#include "cli.h"

#include "capturewindow.h"
#include "capturesession.h"
#include "output.h"
#include "previewwindow.h"
#include "screengrabber.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QCursor>
#include <QDialog>
#include <QGuiApplication>
#include <QImage>
#include <QScreen>
#include <QTextStream>
#include <QTimer>

namespace cli {
namespace {

constexpr int ExitUsage = 1;

struct ParseResult
{
    enum class Status { Run, Help, Error } status = Status::Error;
    CaptureOptions options;
    bool listScreens = false;
    bool launcher = false;
    bool editor = false;
    // Text for standard output when status is Help.
    QString text;
    // Message for standard error when status is Error.
    QString error;
};

QString usageText()
{
    return QStringLiteral(
        "Usage: fireshot <command> [options]\n"
        "\n"
        "Commands:\n"
        "  gui     Show the screen and drag out a region to capture\n"
        "  full    Capture every screen without interaction\n"
        "  screen  Capture one monitor\n"
        "  launcher  Open the capture window (mode, delay, outputs)\n"
        "  editor    Open the editor with the last capture from the history\n"
        "  info    List the monitors and the capture backend\n"
        "\n"
        "The options of a command are listed by: fireshot <command> --help\n");
}

QString commandDescription(CaptureMode mode)
{
    switch (mode) {
    case CaptureMode::Gui:
        return QStringLiteral("Shows the screen and lets a region be dragged out.\n"
                              "Without --path or --clipboard: Enter copies the region, Ctrl+S saves it,\n"
                              "Esc cancels. With a selection, T starts a 5 s countdown that\n"
                              "re-captures the same region automatically (auto-capture).");
    case CaptureMode::Full:
        return QStringLiteral("Captures every screen without interaction.");
    case CaptureMode::Screen:
        return QStringLiteral("Captures one monitor. Without --number that is the monitor under "
                              "the pointer.");
    }
    return QString();
}

void printScreens(QTextStream& out)
{
    const QList<QScreen*> screens = QGuiApplication::screens();
    out << "Backend: "
        << (ScreenGrabber::usesPortal() ? "xdg-desktop-portal" : "Qt screen grab") << '\n';
    out << "Screens: " << screens.size() << '\n';

    QScreen* pointedAt = QGuiApplication::screenAt(QCursor::pos());
    for (int i = 0; i < screens.size(); ++i) {
        const QRect geometry = screens[i]->geometry();
        out << QStringLiteral("  %1  %2  %3x%4 at %5,%6  scale %7%8\n")
                 .arg(i)
                 .arg(screens[i]->name(), -16)
                 .arg(geometry.width())
                 .arg(geometry.height())
                 .arg(geometry.x())
                 .arg(geometry.y())
                 .arg(screens[i]->devicePixelRatio(), 0, 'f', 2)
                 .arg(screens[i] == pointedAt ? QStringLiteral("  (pointer)") : QString());
    }
    out.flush();
}

bool parseMilliseconds(const QCommandLineParser& parser,
                       const QCommandLineOption& option,
                       int* value,
                       QString* error)
{
    bool ok = false;
    const int parsed = parser.value(option).toInt(&ok);
    if (!ok || parsed < 0) {
        *error = QStringLiteral("%1 needs a number of milliseconds, 0 or more.")
                   .arg(QStringLiteral("--") + option.names().last());
        return false;
    }
    *value = parsed;
    return true;
}

ParseResult parse(const QStringList& arguments)
{
    ParseResult result;
    const QStringList args = arguments.mid(1);

    if (args.isEmpty() || args.first() == QLatin1String("-h") || args.first() == QLatin1String("--help")) {
        result.status = ParseResult::Status::Help;
        result.text = usageText();
        return result;
    }
    if (args.first() == QLatin1String("-v") || args.first() == QLatin1String("--version")) {
        result.status = ParseResult::Status::Help;
        result.text = QCoreApplication::applicationName() + QLatin1Char(' ')
                      + QCoreApplication::applicationVersion() + QLatin1Char('\n');
        return result;
    }

    const QString command = args.first();
    if (command == QLatin1String("info")) {
        result.status = ParseResult::Status::Run;
        result.listScreens = true;
        return result;
    }

    CaptureOptions& options = result.options;
    if (command == QLatin1String("gui")) {
        options.mode = CaptureMode::Gui;
    } else if (command == QLatin1String("full")) {
        options.mode = CaptureMode::Full;
    } else if (command == QLatin1String("screen")) {
        options.mode = CaptureMode::Screen;
    } else if (command == QLatin1String("launcher")) {
        result.status = ParseResult::Status::Run;
        result.launcher = true;
        return result;
    } else if (command == QLatin1String("editor")) {
        result.status = ParseResult::Status::Run;
        result.editor = true;
        return result;
    } else if (command.startsWith(QLatin1Char('-'))) {
        result.error = QStringLiteral("The command comes first, for example: fireshot gui --delay 3000");
        return result;
    } else {
        result.error = QStringLiteral("Unknown command '%1'.").arg(command);
        return result;
    }

    QCommandLineParser parser;
    parser.setApplicationDescription(commandDescription(options.mode));
    const QCommandLineOption helpOption = parser.addHelpOption();
    const QCommandLineOption versionOption = parser.addVersionOption();

    const QCommandLineOption delayOption({ QStringLiteral("d"), QStringLiteral("delay") },
                                         QStringLiteral("Wait <ms> before capturing."),
                                         QStringLiteral("ms"),
                                         QStringLiteral("0"));
    const QCommandLineOption countdownOption(
      QStringLiteral("countdown"),
      QStringLiteral("Show the countdown overlay during a delay: auto or never."),
      QStringLiteral("mode"),
      QStringLiteral("auto"));
    const QCommandLineOption settleOption(
      QStringLiteral("settle"),
      QStringLiteral("Pause <ms> between hiding the overlay and capturing."),
      QStringLiteral("ms"),
      QStringLiteral("250"));
    const QCommandLineOption clipboardOption({ QStringLiteral("c"), QStringLiteral("clipboard") },
                                             QStringLiteral("Copy the capture to the clipboard."));
    const QCommandLineOption pathOption({ QStringLiteral("p"), QStringLiteral("path") },
                                        QStringLiteral("Save to <path>: a directory or a PNG file."),
                                        QStringLiteral("path"));
    const QCommandLineOption rawOption({ QStringLiteral("r"), QStringLiteral("raw") },
                                       QStringLiteral("Write the PNG capture to standard output."));
    const QCommandLineOption previewOption(
      QStringLiteral("preview"),
      QStringLiteral("Show a preview window with Copy / Save / Close after the capture."));
    const QCommandLineOption numberOption({ QStringLiteral("n"), QStringLiteral("number") },
                                          QStringLiteral("Monitor to capture, counted from 0. See: fireshot info"),
                                          QStringLiteral("n"));
    const QCommandLineOption autocaptureOption(
      QStringLiteral("autocapture"),
      QStringLiteral("After the region is dragged, count down <ms> and re-capture the same region "
                     "automatically (e.g. --autocapture 3000). T does the same with 5 s."),
      QStringLiteral("ms"));
    parser.addOptions({ delayOption,
                        countdownOption,
                        settleOption,
                        clipboardOption,
                        pathOption,
                        rawOption,
                        previewOption });
    if (options.mode == CaptureMode::Screen) {
        parser.addOption(numberOption);
    }
    if (options.mode == CaptureMode::Gui) {
        parser.addOption(autocaptureOption);
    }

    // QCommandLineParser takes the first element as the program name and
    // skips it; put it back so the command stays a positional argument.
    if (!parser.parse(QStringList{ arguments.constFirst() } + args)) {
        result.error = parser.errorText();
        return result;
    }
    if (parser.isSet(versionOption)) {
        result.status = ParseResult::Status::Help;
        result.text = QCoreApplication::applicationName() + QLatin1Char(' ')
                      + QCoreApplication::applicationVersion() + QLatin1Char('\n');
        return result;
    }
    if (parser.isSet(helpOption)) {
        result.status = ParseResult::Status::Help;
        // QCommandLineParser prints the application name; the command belongs there too.
        result.text = parser.helpText();
        // QCommandLineParser prints the executable path; the command belongs in the usage line.
        result.text.replace(QStringLiteral("Usage: ") + arguments.constFirst() + QLatin1Char(' '),
                            QStringLiteral("Usage: fireshot ") + command + QLatin1Char(' '));
        return result;
    }
    if (parser.positionalArguments().size() != 1) {
        result.error = QStringLiteral("Unexpected argument '%1'.").arg(parser.positionalArguments().value(1));
        return result;
    }

    if (parser.isSet(delayOption)
        && !parseMilliseconds(parser, delayOption, &options.delayMilliseconds, &result.error)) {
        return result;
    }
    if (parser.isSet(settleOption)
        && !parseMilliseconds(parser, settleOption, &options.settleMilliseconds, &result.error)) {
        return result;
    }
    if (parser.isSet(countdownOption)) {
        const QString mode = parser.value(countdownOption);
        if (mode == QLatin1String("auto")) {
            options.countdown = CountdownPolicy::Auto;
        } else if (mode == QLatin1String("never")) {
            options.countdown = CountdownPolicy::Never;
        } else {
            result.error = QStringLiteral("--countdown needs auto or never, not '%1'.").arg(mode);
            return result;
        }
    }
    if (parser.isSet(numberOption)) {
        if (options.mode != CaptureMode::Screen) {
            result.error = QStringLiteral("--number belongs to the screen command.");
            return result;
        }
        bool ok = false;
        options.screenIndex = parser.value(numberOption).toInt(&ok);
        if (!ok || options.screenIndex < 0) {
            result.error = QStringLiteral("--number needs a monitor number, 0 or more.");
            return result;
        }
    }

    options.clipboard = parser.isSet(clipboardOption);
    options.savePath = parser.value(pathOption);
    options.raw = parser.isSet(rawOption);
    options.preview = parser.isSet(previewOption);
    if (parser.isSet(autocaptureOption)
        && !parseMilliseconds(parser, autocaptureOption, &options.autocaptureMilliseconds, &result.error)) {
        return result;
    }

    result.status = ParseResult::Status::Run;
    return result;
}

} // namespace

int run(QApplication& app, const QStringList& arguments)
{
    const ParseResult parsed = parse(arguments);

    if (parsed.status == ParseResult::Status::Help) {
        QTextStream out(stdout);
        out << parsed.text;
        out.flush();
        return CaptureSession::ExitSuccess;
    }
    if (parsed.status == ParseResult::Status::Error) {
        QTextStream err(stderr);
        err << "fireshot: " << parsed.error << "\n\n" << usageText();
        err.flush();
        return ExitUsage;
    }
    if (parsed.listScreens) {
        QTextStream out(stdout);
        printScreens(out);
        return CaptureSession::ExitSuccess;
    }
    if (parsed.launcher) {
        auto* window = new CaptureWindow;
        QObject::connect(window, &QDialog::finished, &app, [&app](int) { app.quit(); });
        window->show();
        return app.exec();
    }
    if (parsed.editor) {
        const QString path = PreviewWindow::latestHistoryImage();
        QImage image(path);
        if (path.isEmpty() || image.isNull()) {
            QTextStream err(stderr);
            err << "fireshot: no capture in the history yet.\n";
            err.flush();
            return CaptureSession::ExitFailure;
        }
        auto* preview = new PreviewWindow(image);
        preview->setAttribute(Qt::WA_DeleteOnClose);
        QObject::connect(preview, &PreviewWindow::copyRequested, &app, [preview](const QImage& annotated) {
            QString error;
            if (!Output::copyToClipboard(annotated, &error)) {
                QTextStream(stderr) << "fireshot: " << error << "\n";
                return;
            }
            preview->confirmAndClose(QCoreApplication::translate("PreviewWindow", "Copied to clipboard"));
        });
        QObject::connect(preview, &PreviewWindow::saveRequested, &app, [preview](const QImage& annotated) {
            QString error;
            const QString target = Output::targetFilePath(Output::defaultDirectory(), &error);
            if (target.isEmpty() || !Output::writeToPath(annotated, target, &error)) {
                QTextStream(stderr) << "fireshot: " << error << "\n";
                return;
            }
            preview->confirmAndClose(QStringLiteral("Saved to %1").arg(target));
        });
        QObject::connect(preview, &QDialog::accepted, &app, [&app] { app.exit(CaptureSession::ExitSuccess); });
        QObject::connect(preview, &QDialog::rejected, &app, [&app] { app.exit(CaptureSession::ExitSuccess); });
        preview->show();
        return app.exec();
    }

    const CaptureOptions& options = parsed.options;
    if (options.mode != CaptureMode::Gui
        && options.savePath.isEmpty() && !options.clipboard && !options.raw && !options.preview) {
        QTextStream err(stderr);
        err << "fireshot: choose at least one of --path, --clipboard, --raw or --preview.\n";
        err.flush();
        return ExitUsage;
    }

    auto* session = new CaptureSession(options, &app);
    QObject::connect(session, &CaptureSession::done, &app, [&app](int exitCode) {
        app.exit(exitCode);
    });
    QTimer::singleShot(0, session, &CaptureSession::start);
    return app.exec();
}

} // namespace cli
