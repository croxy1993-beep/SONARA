#include "auth/DiscordAuth.h"
#include "player/Player.h"
#include "presence/RichPresence.h"
#include <QSettings>
#include <QDesktopServices>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QStandardPaths>

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("Sonara");
    app.setApplicationVersion(SONARA_VERSION);
    app.setWindowIcon(QIcon(":/qt/qml/SonaraApp/assets/sonara.png"));
    DiscordAuth::Config c;
    c.clientId = qEnvironmentVariable("SONARA_DISCORD_CLIENT_ID", SONARA_CLIENT_ID);
    c.tokenPath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/session.bin";
    c.openBrowser = [](const QUrl &u) { QDesktopServices::openUrl(u); };
    DiscordAuth auth(c);
    Player player(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/library.json");
    RichPresence presence(c.clientId);
    QSettings settings("Sonara", "Sonara");
    presence.setEnabled(settings.value("richPresence", true).toBool());
    QObject::connect(&presence, &RichPresence::enabledChanged, &app,
                     [&](bool on) { settings.setValue("richPresence", on); });
    auto publish = [&] {
        presence.update(auth.loggedIn() && player.playing(), player.songTitle(), player.artist(),
                        player.position(), player.duration());
    };
    QObject::connect(&player, &Player::changed, &app, publish);
    QObject::connect(&player, &Player::timeChanged, &app, publish);
    QObject::connect(&auth, &DiscordAuth::changed, &app, publish);
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("presence", &presence);
    engine.rootContext()->setContextProperty("player", &player);
    engine.rootContext()->setContextProperty("auth", &auth);
    engine.load(QUrl("qrc:/qt/qml/SonaraApp/qml/Main.qml"));
    if (engine.rootObjects().isEmpty()) return 1;
    auth.restore();
    return app.exec();
}
