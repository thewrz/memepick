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

namespace
{
/** Applies one invocation's arguments; shared by the first launch and by later launches forwarded over D-Bus. */
void handleInvocation(Picker &picker, const QStringList &arguments, const QString &workingDirectory)
{
    QCommandLineParser parser;
    const QCommandLineOption service(QStringLiteral("service"), QStringLiteral("Start in the background without showing the picker."));
    const QCommandLineOption setDirectory(QStringLiteral("set-directory"), QStringLiteral("Pick from <folder> from now on."), QStringLiteral("folder"));
    const QCommandLineOption mode(QStringLiteral("mode"), QStringLiteral("Open in <mode>: local, gif, emoji or favorites."), QStringLiteral("mode"));
    const QCommandLineOption setGifKey(QStringLiteral("set-gif-key"), QStringLiteral("Use <key> as the KLIPY API key for GIF search."), QStringLiteral("key"));
    parser.addOptions({service, setDirectory, mode, setGifKey});
    // A bare D-Bus activation carries no argv at all. parse(), not process(): process() exits on a
    // bad argument, and a forwarded launch must never take the running instance down.
    if (!parser.parse(arguments.isEmpty() ? QStringList{QStringLiteral("memepick")} : arguments)) {
        qWarning().noquote() << parser.errorText();
        return;
    }

    if (parser.isSet(setGifKey)) {
        picker.setGifKey(parser.value(setGifKey));
        return;
    }
    if (parser.isSet(setDirectory)) {
        picker.setDirectory(QDir(workingDirectory).absoluteFilePath(parser.value(setDirectory)));
        return;
    }
    if (!parser.isSet(service)) {
        picker.show(parser.value(mode));
    }
}
}

int main(int argc, char *argv[])
{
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

    handleInvocation(picker, QCoreApplication::arguments(), QDir::currentPath());
    return QCoreApplication::exec();
}
