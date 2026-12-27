#include "MainWindow.h"
#include "Theme.h"

#include <QApplication>
#include <QDir>
#include <QFont>
#include <QIcon>
#include <QStyleFactory>
#include <QTimer>

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("XCL"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("xclmc.cn"));
    QCoreApplication::setApplicationName(QStringLiteral("XCL work"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("XCL work"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.2"));

    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QFont f(QStringLiteral("Microsoft YaHei UI"), 10);
    f.setHintingPreference(QFont::PreferNoHinting);
    app.setFont(f);
    app.setWindowIcon(QIcon(QStringLiteral(":/app.ico")));
    app.setStyleSheet(appStyleSheet());

    QString selftestDir;
    const QStringList args = app.arguments();
    const int stIdx = args.indexOf(QStringLiteral("--selftest"));
    if (stIdx >= 0) {
        selftestDir = QDir(args.value(stIdx + 1, QStringLiteral("docs/selftest"))).absolutePath();
        if (QDir(selftestDir).exists()) QDir(selftestDir).removeRecursively();
        QDir(selftestDir).mkpath(QStringLiteral("data"));
        qputenv("XCLWORK_DATA_DIR", QDir(selftestDir).filePath(QStringLiteral("data")).toLocal8Bit());
    }

    MainWindow w;
    w.show();
    if (!selftestDir.isEmpty()) {
        QTimer::singleShot(700, &w, [&w, selftestDir]() { w.runSelfTest(selftestDir); });
    }
    return app.exec();
}
