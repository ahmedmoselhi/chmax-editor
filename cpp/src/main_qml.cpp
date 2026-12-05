#include "qmlcontroller.h"

#ifdef Q_OS_WIN
// Build as a GUI (Windows) subsystem app so no console / cmd window appears
// when the .exe is launched on Windows.  mainCRTStartup is the normal C-RT
// entry point that calls main(), so argc/argv still work as expected.
#pragma comment(linker, "/SUBSYSTEM:windows /ENTRY:mainCRTStartup")
#endif

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QIcon>
#include <QDir>
#include <QFile>
#include <QTextStream>

static QString readAppVersion() {
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        QDir(appDir).filePath(QStringLiteral("version.txt")),
        QDir(appDir).filePath(QStringLiteral("../version.txt")),
        QDir(appDir).filePath(QStringLiteral("../../version.txt")),
        QCoreApplication::applicationDirPath() + QStringLiteral("/version.txt"),
    };
    for (const QString& path : candidates) {
        QFile f(path);
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QString v = QTextStream(&f).readAll().trimmed();
            if (!v.isEmpty()) return v;
        }
    }
    return QStringLiteral("0.0.0");
}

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

    const QStringList args = QCoreApplication::arguments();
    const bool smokeTest = args.contains(QStringLiteral("--smoke-test"));

    QmlController controller;
    for (int i = 1; i < args.size(); ++i) {
        if (args.at(i).startsWith(QStringLiteral("--")))
            continue;
        controller.openFile(args.at(i));
        break;
    }

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("controller"), &controller);
    // Expose the version from version.txt so the UI always shows the build
    // version without hardcoding it in QML.
    engine.rootContext()->setContextProperty(QStringLiteral("appVersion"), readAppVersion());

    QString qmlPath = QDir(appDir).filePath(QStringLiteral("qml/Main.qml"));
    if (!QFile::exists(qmlPath)) qmlPath = QDir(appDir).filePath(QStringLiteral("../qml/Main.qml"));
    if (!QFile::exists(qmlPath)) qmlPath = QDir(appDir).filePath(QStringLiteral("../share/chmax-editor/qml/Main.qml"));
    QUrl url = QUrl::fromLocalFile(qmlPath);

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.load(url);

    if (smokeTest)
        return engine.rootObjects().isEmpty() ? 1 : 0;

    return app.exec();
}
