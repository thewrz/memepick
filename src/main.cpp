#include "emojimodel.h"
#include "favoritesmodel.h"
#include "gifmodel.h"
#include "mediamodel.h"
#include "picker.h"
#include "settings.h"
#include "thumbnailcache.h"
#include "thumbnailprovider.h"

#include <KDBusService>

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

#include <cstdio>
#include <optional>

namespace
{
const QString serviceOption = QStringLiteral("service");
const QString setDirectoryOption = QStringLiteral("set-directory");
const QString addDirectoryOption = QStringLiteral("add-directory");
const QString settingsOption = QStringLiteral("settings");
const QString modeOption = QStringLiteral("mode");
const QString setGifKeyOption = QStringLiteral("set-gif-key");

void describeOptions(QCommandLineParser &parser)
{
    parser.setApplicationDescription(QStringLiteral("Pick local media, GIFs and emoji with fuzzy search and paste into the focused app."));
    parser.addOptions({
        {serviceOption, QStringLiteral("Start in the background without showing the picker.")},
        {modeOption, QStringLiteral("Open in <mode>: local, gif, emoji or favorites."), QStringLiteral("mode")},
        {settingsOption, QStringLiteral("Open the settings window.")},
        {setDirectoryOption, QStringLiteral("Pick from <folder> only, from now on."), QStringLiteral("folder")},
        {addDirectoryOption, QStringLiteral("Also pick from <folder>."), QStringLiteral("folder")},
        {setGifKeyOption, QStringLiteral("Use <key> as the KLIPY API key for GIF search."), QStringLiteral("key")},
    });
}

/**
 * Answers --help and --version, and rejects bad arguments, in the process the user actually ran:
 * anything else is handed to the running instance, whose output they would never see.
 * Returns the exit code when the invocation ends here.
 */
std::optional<int> answerLocally(const QStringList &arguments)
{
    QCommandLineParser parser;
    describeOptions(parser);
    const QCommandLineOption help = parser.addHelpOption();
    const QCommandLineOption version = parser.addVersionOption();
    if (!parser.parse(arguments)) {
        fputs(qPrintable(parser.errorText() + QLatin1Char('\n')), stderr);
        return 2;
    }
    if (parser.isSet(help)) {
        fputs(qPrintable(parser.helpText()), stdout);
        return 0;
    }
    if (parser.isSet(version)) {
        fputs(qPrintable(QStringLiteral("memepick %1\n").arg(QCoreApplication::applicationVersion())), stdout);
        return 0;
    }
    return std::nullopt;
}

/** Applies one invocation's arguments; shared by the first launch and by later launches forwarded over D-Bus. */
void handleInvocation(Picker &picker, const QStringList &arguments, const QString &workingDirectory)
{
    QCommandLineParser parser;
    describeOptions(parser);
    // A bare D-Bus activation carries no argv at all. parse(), not process(): process() exits on a
    // bad argument, and a forwarded launch must never take the running instance down.
    if (!parser.parse(arguments.isEmpty() ? QStringList{QStringLiteral("memepick")} : arguments)) {
        qWarning().noquote() << parser.errorText();
        return;
    }

    if (parser.isSet(setGifKeyOption)) {
        picker.setGifKey(parser.value(setGifKeyOption));
        return;
    }
    const QDir invokedFrom(workingDirectory);
    if (parser.isSet(setDirectoryOption)) {
        picker.setDirectories({QDir::cleanPath(invokedFrom.absoluteFilePath(parser.value(setDirectoryOption)))});
        return;
    }
    if (parser.isSet(addDirectoryOption)) {
        picker.addDirectory(invokedFrom.absoluteFilePath(parser.value(addDirectoryOption)));
        return;
    }
    if (parser.isSet(settingsOption)) {
        picker.openSettings();
        return;
    }
    if (!parser.isSet(serviceOption)) {
        picker.show(parser.value(modeOption));
    }
}
}

int main(int argc, char *argv[])
{
    // For runs with stderr attached; the journal carries the category in its own field instead.
    qSetMessagePattern(QStringLiteral("%{if-category}%{category}: %{endif}%{message}"));
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationDomain(QStringLiteral("thewrz.github.io"));
    QCoreApplication::setApplicationName(QStringLiteral("memepick"));
    QCoreApplication::setApplicationVersion(QStringLiteral(MEMEPICK_VERSION));
    QGuiApplication::setDesktopFileName(QStringLiteral("io.github.thewrz.memepick"));
    // This is a resident service: neither a hidden window nor a finished KIO job (KJob holds a
    // QEventLoopLocker) may end it.
    QGuiApplication::setQuitOnLastWindowClosed(false);
    QCoreApplication::setQuitLockEnabled(false);
    if (QQuickStyle::name().isEmpty()) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }

    if (const auto exitCode = answerLocally(QCoreApplication::arguments())) {
        return *exitCode;
    }

    // Unique: a second launch hands its arguments to the running instance and exits.
    const KDBusService dbusService(KDBusService::Unique);

    ThumbnailCache thumbnails;
    MediaModel model(&thumbnails);
    EmojiModel emojiModel;
    FavoritesModel favoritesModel;
    GifModel gifModel(Settings::gifKey());
    Picker picker(&model, &gifModel, &emojiModel, &favoritesModel);
    QObject::connect(&dbusService, &KDBusService::activateRequested, &picker, [&picker](const QStringList &arguments, const QString &workingDirectory) {
        handleInvocation(picker, arguments, workingDirectory);
    });

    // The "Settings" entry in the launcher's context menu arrives as a desktop action.
    QObject::connect(&dbusService, &KDBusService::activateActionRequested, &picker, [&picker](const QString &action) {
        if (action == QLatin1String("Settings")) {
            picker.openSettings();
        }
    });

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("thumb"), new ThumbnailProvider(&thumbnails));
    engine.rootContext()->setContextProperty(QStringLiteral("picker"), &picker);
    engine.rootContext()->setContextProperty(QStringLiteral("mediaModel"), &model);
    engine.rootContext()->setContextProperty(QStringLiteral("emojiModel"), &emojiModel);
    engine.rootContext()->setContextProperty(QStringLiteral("gifModel"), &gifModel);
    engine.rootContext()->setContextProperty(QStringLiteral("favoritesModel"), &favoritesModel);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] {
        QCoreApplication::exit(1);
    }, Qt::QueuedConnection);
    engine.loadFromModule("memepick", "Main");
    engine.loadFromModule("memepick", "SettingsWindow");

    handleInvocation(picker, QCoreApplication::arguments(), QDir::currentPath());
    return QCoreApplication::exec();
}
