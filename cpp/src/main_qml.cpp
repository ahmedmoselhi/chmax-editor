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
        QDir(appDir).filePath(QStringLiteral("../share/chmax-editor/version.txt")),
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

    // DEB/RPM/AppImage packages keep Qt privately under different prefixes.
    // Configure Qt before QApplication creates so the executable behaves the
    // same regardless of which launcher or shell wrapper invoked it.
    const QString appDir = QFileInfo(QString::fromLocal8Bit(argv[0])).absoluteDir().absolutePath();
    const QStringList privateRoots = {
        appDir,
        QDir(appDir).filePath(QStringLiteral("..")),
        QDir(appDir).filePath(QStringLiteral("../../..")),
    };
    QStringList pluginPaths;
    QStringList qmlPaths;
    for (const QString& root : privateRoots) {
        const QString candidates[] = {
            QDir(root).filePath(QStringLiteral("plugins")),
            QDir(root).filePath(QStringLiteral("usr/plugins")),
            QDir(root).filePath(QStringLiteral("../usr/plugins")),
        };
        for (const QString& path : candidates) {
            if (QDir(path).exists() && !pluginPaths.contains(path)) pluginPaths.append(path);
        }
        const QString qmlCandidates[] = {
            QDir(root).filePath(QStringLiteral("qml")),
            QDir(root).filePath(QStringLiteral("share/chmax-editor/qml")),
            QDir(root).filePath(QStringLiteral("usr/share/chmax-editor/qml")),
            QDir(root).filePath(QStringLiteral("../share/chmax-editor/qml")),
        };
        for (const QString& path : qmlCandidates) {
            if (QDir(path).exists() && !qmlPaths.contains(path)) qmlPaths.append(path);
        }
    }
    if (!pluginPaths.isEmpty()) {
        const QString existing = QString::fromLocal8Bit(qgetenv("QT_PLUGIN_PATH"));
        pluginPaths.append(existing.split(QDir::listSeparator(), Qt::SkipEmptyParts));
        qputenv("QT_PLUGIN_PATH", pluginPaths.join(QDir::listSeparator()).toLocal8Bit());

        QStringList platformPaths;
        for (const QString& pluginPath : pluginPaths) {
            const QString platformPath = QDir(pluginPath).filePath(QStringLiteral("platforms"));
            if (QDir(platformPath).exists()) platformPaths.append(platformPath);
        }
        if (!platformPaths.isEmpty())
            qputenv("QT_QPA_PLATFORM_PLUGIN_PATH",
                    platformPaths.join(QDir::listSeparator()).toLocal8Bit());

#ifdef Q_OS_LINUX
        // The Qt binaries bundled into the DEB/RPM/AppImage packages ship
        // without the GTK3 platform theme plugin (libqgtk3.so), which is
        // what gives the portable/system build its native GTK file dialog.
        // Without it QFileDialog falls back to Qt's small built-in dialog.
        // The bundled xdgdesktopportal theme provides the same native
        // chooser through the desktop portal instead, so select it
        // automatically when gtk3 is unavailable in the private plugins.
        if (qgetenv("QT_QPA_PLATFORMTHEME").isEmpty()) {
            bool hasGtk3 = false;
            bool hasPortal = false;
            for (const QString& pluginPath : pluginPaths) {
                const QString themes = QDir(pluginPath).filePath(QStringLiteral("platformthemes"));
                hasGtk3 = hasGtk3 || QFileInfo::exists(QDir(themes).filePath(QStringLiteral("libqgtk3.so")));
                hasPortal = hasPortal || QFileInfo::exists(QDir(themes).filePath(QStringLiteral("libqxdgdesktopportal.so")));
            }
            if (!hasGtk3 && hasPortal)
                qputenv("QT_QPA_PLATFORMTHEME", "xdgdesktopportal");
        }
#endif
    }
    if (!qmlPaths.isEmpty()) {
        const QString existing = QString::fromLocal8Bit(qgetenv("QML_IMPORT_PATH"));
        qmlPaths.append(existing.split(QDir::listSeparator(), Qt::SkipEmptyParts));
        const QByteArray qmlImports = qmlPaths.join(QDir::listSeparator()).toLocal8Bit();
        qputenv("QML_IMPORT_PATH", qmlImports);
        qputenv("QML2_IMPORT_PATH", qmlImports);
    }

    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("CHMax"));
    app.setApplicationName(QStringLiteral("CHMax Editor"));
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

    QString qmlPath;
    const QStringList qmlCandidates = {
        QDir(appDir).filePath(QStringLiteral("qml/Main.qml")),
        QDir(appDir).filePath(QStringLiteral("../qml/Main.qml")),
        QDir(appDir).filePath(QStringLiteral("../share/chmax-editor/qml/Main.qml")),
        QDir(appDir).filePath(QStringLiteral("../usr/share/chmax-editor/qml/Main.qml")),
        QDir(appDir).filePath(QStringLiteral("../../share/chmax-editor/qml/Main.qml")),
        QDir(appDir).filePath(QStringLiteral("../../usr/share/chmax-editor/qml/Main.qml")),
    };
    for (const QString& candidate : qmlCandidates) {
        if (QFile::exists(candidate)) { qmlPath = candidate; break; }
    }
    QUrl url = QUrl::fromLocalFile(qmlPath);

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.load(url);

    if (smokeTest)
        return engine.rootObjects().isEmpty() ? 1 : 0;

    return app.exec();
}
