#include "qmlcontroller.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QIcon>
#include <QDir>
#include <QFile>

int main(int argc, char* argv[]) {
    qputenv("QML_DISABLE_DISK_CACHE", "1");
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("CHMax"));
    app.setApplicationName(QStringLiteral("CHMax Editor"));
    app.setWindowIcon(QIcon(QStringLiteral("/home/midoo/chmax-editor/cpp/assets/chmax.svg")));

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QmlController controller;
    if (argc > 1) {
        controller.openFile(QString::fromLocal8Bit(argv[1]));
    }

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("controller"), &controller);

    const QString qmlPath = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("../qml/Main.qml"));
    QUrl url = QUrl::fromLocalFile(qmlPath);
    if (!QFile::exists(qmlPath)) {
        url = QUrl::fromLocalFile(QStringLiteral("/home/midoo/chmax-editor/cpp/qml/Main.qml"));
    }

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.load(url);

    return app.exec();
}
