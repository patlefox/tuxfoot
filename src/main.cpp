#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QIcon>

#include "core/GameWorld.h"
#include "core/GameLoop.h"
#include "bridge/SceneBridge.h"
#include "i18n/Localization.h"
#include "config/KeyConfig.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName("TuxFoot");
    app.setWindowIcon(QIcon(":/qt/qml/TuxFoot/icons/tuxfoot.png"));

    // Backend graphique laissé au défaut de Qt 6 : Vulkan sous Linux.
    // Repli possible sur une machine sans pilote Vulkan :
    //   qputenv("QSG_RHI_BACKEND", "opengl");

    // Cœur du jeu : le monde, le pont vers QML et la boucle à pas fixe.
    GameWorld world;
    SceneBridge bridge(&world);
    GameLoop loop(&world, &bridge);

    // Localisation (langue du système, repli anglais), exposée sous "i18n".
    Localization i18n;

    // Configuration des touches (JSON), exposée sous "keys".
    KeyConfig keyConfig(&world);

    // Le moteur QML est déclaré EN DERNIER : il sera donc détruit EN PREMIER à
    // la fermeture, avant les objets qu'il expose (game, i18n, keys). Sinon, à
    // l'extinction, ces objets seraient détruits alors que QML les référence
    // encore → "TypeError: Cannot read property … of null".
    QQmlApplicationEngine engine;

    // Le pont est exposé à QML sous le nom "game".
    engine.rootContext()->setContextProperty("game", &bridge);
    engine.rootContext()->setContextProperty("i18n", &i18n);
    engine.rootContext()->setContextProperty("keys", &keyConfig);

    // Chargement compatible Qt 6.4 (loadFromModule n'existe qu'à partir de 6.5).
    // Les .qml du module sont embarqués sous ce chemin de ressource.
    const QUrl mainUrl(QStringLiteral("qrc:/qt/qml/TuxFoot/qml/Main.qml"));
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreated,
        &app, [mainUrl](QObject *obj, const QUrl &objUrl) {
            if (!obj && mainUrl == objUrl)
                QCoreApplication::exit(-1);
        },
        Qt::QueuedConnection);

    engine.load(mainUrl);

    loop.start();

    return app.exec();
}
