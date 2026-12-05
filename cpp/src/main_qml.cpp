#include "qmlcontroller.h"

#include <QApplication>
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
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("CHMax"));
    app.setApplicationName(QStringLiteral("CHMax Editor"));
    const QString appDir = QCoreApplication::applicationDirPath();
    // The window icon uses the rasterised brand mark so it renders identically
    // on every platform without depending on the Qt SVG image plugin.
    QString iconPath = QDir(appDir).filePath(QStringLiteral("../qml/assets/brand/logo.png"));
    if (!QFile::exists(iconPath)) iconPath = QDir(appDir).filePath(QStringLiteral("qml/assets/brand/logo.png"));
    if (!QFile::exists(iconPath)) iconPath = QDir(appDir).filePath(QStringLiteral("../share/chmax-editor/qml/assets/brand/logo.png"));
    if (!QFile::exists(iconPath)) iconPath = QDir(appDir).filePath(QStringLiteral("../assets/chmax.svg"));
    if (!QFile::exists(iconPath)) iconPath = QDir(appDir).filePath(QStringLiteral("../share/chmax-editor/assets/chmax.svg"));
    if (!QFile::exists(iconPath)) iconPath = QDir(appDir).filePath(QStringLiteral("assets/chmax.svg"));
    app.setWindowIcon(QIcon(iconPath));

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QmlController controller;
    if (argc > 1) {
        controller.openFile(QString::fromLocal8Bit(argv[1]));
    }

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("controller"), &controller);

    QString qmlPath = QDir(appDir).filePath(QStringLiteral("qml/Main.qml"));
    if (!QFile::exists(qmlPath)) qmlPath = QDir(appDir).filePath(QStringLiteral("../qml/Main.qml"));
    if (!QFile::exists(qmlPath)) qmlPath = QDir(appDir).filePath(QStringLiteral("../share/chmax-editor/qml/Main.qml"));
    QUrl url = QUrl::fromLocalFile(qmlPath);

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.load(url);

    return app.exec();
}
