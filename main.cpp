#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

#include "src/core/app/app.h"
#include "src/playground.h"
#include "src/core/database/storage_service.h"
#include "src/core/app/main_helper.h"

int main(int argc, char *argv[])
{
    // set Qt Quick Controls style to Basic (fixes customization warnings)
    QQuickStyle::setStyle("Basic");
    
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    TFUtils();
    // const QUrl url(u"qrc:/qt/qml/TaskForge/Main.qml"_qs);
    // Note: objectCreationFailed is Qt6.3+, using rootObjects().isEmpty() check instead for Qt6.2 compatibility

    MainHelper::registerEngine(&engine);
    // App mapp(app, engine);
    // mapp.setup();
    App::initialize(app, engine);

    // engine.load(url);
    engine.load(QUrl("qrc:/TaskForge/ui/App.qml"));
    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    Playground::play();

    return app.exec();
}
