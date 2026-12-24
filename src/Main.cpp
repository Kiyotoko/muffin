#include <Config.hpp>
#include <MainWindow.hpp>
#include <Packages.hpp>
#include <QApplication>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMessageBox>
#include <QMessageLogContext>
#include <QObject>
#include <QProcess>
#include <QString>
#include <QStyleHints>
#include <QtLogging>
#include <Reflector.hpp>
#include <rfl/DefaultVal.hpp>
#include <rfl/json.hpp>
#include <rfl/toml.hpp>

void debugMessageHandler(
    QtMsgType type, const QMessageLogContext& context, const QString& msg) {
    static QFile debugFile(
        QString("log/%1.log").arg(QDate::currentDate().toString("yyyy-MM-dd")));

    QString logMsg = qFormatLogMessage(type, context, msg);

    if (!debugFile.isOpen() &&
        !debugFile.open(
            QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        // Continue outputting to the console
        fprintf(stderr, "%s\n", logMsg.toUtf8().constData());
        fflush(stderr);
        return;
    }

    QTextStream out(&debugFile);
    out << logMsg << '\n';
}

void loadApps(Config& config) {
    auto path = (QCoreApplication::applicationDirPath() + "/Apps.json");
    if (!QFileInfo(path).exists()) {
        qWarning() << "Apps file not found, skipping";
        return;
    }
    qInfo("Reading apps from: '%s'", qUtf8Printable(path));

    auto result = rfl::json::load<std::vector<std::shared_ptr<AppConfig>>>(
        path.toStdString());
    if (!result) {
        qWarning() << "JSON parsing failed:" << result.error().what();
        return;
    }

    auto apps = result.value();
    // Extend the config with the loaded apps.
    config.apps.reserve(
        config.apps.size() + distance(apps.begin(), apps.end()));
    config.apps.insert(config.apps.end(), apps.begin(), apps.end());
}

void loadConfig() {
    auto path = (QCoreApplication::applicationDirPath() + "/Muffin.toml");
    if (!QFileInfo(path).exists()) {
        QFile::copy(":/assets/Muffin.toml", path);
        QFile::setPermissions(
            path, QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                      QFileDevice::ReadUser | QFileDevice::WriteUser);
    }
    qInfo("Reading configuration from: '%s'", qUtf8Printable(path));

    auto result = rfl::toml::load<Config>(path.toStdString());
    if (!result) {
        qCritical() << "TOML parsing failed:" << result.error().what();
        QMessageBox msgBox;
        msgBox.setText(
            QString("TOML parsing failed: %1").arg(result.error().what()));
        msgBox.setInformativeText(
            "Do you want to create a backup and restore the default config?");
        msgBox.setStandardButtons(QMessageBox::Ignore | QMessageBox::Retry |
                                  QMessageBox::RestoreDefaults);
        msgBox.setDefaultButton(QMessageBox::RestoreDefaults);
        int ret = msgBox.exec();
        switch (ret) {
            case QMessageBox::RestoreDefaults: {
                int counter = 0;
                while (!QFile::rename(
                    path, QString("%1.%2.back").arg(path).arg(counter))) {
                    counter++;
                }
                [[fallthrough]];
            }
            case QMessageBox::Retry:
                loadConfig();
                [[fallthrough]];
            case QMessageBox::Ignore:
            default:
                return;
        }
    }

    auto config = result.value();
    loadApps(config);
    getConfigLock().set(config);
}

/** Entry into the application. This starts a new qt application and sets the
 * main window as the primary window. */
int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    QString logDirPath = QCoreApplication::applicationDirPath() + "/log";
    QDir logDir(logDirPath);
    if (!logDir.exists()) {
        QDir().mkpath(logDirPath);
    }

    qSetMessagePattern(
        "[%{type} %{time yyyy-MM-dd h:mm:ss.zzz ttt}] - %{message}");
    qInstallMessageHandler(debugMessageHandler);

    QFont font("Segoe UI", 11);
    app.setFont(font);

    Q_INIT_RESOURCE(breeze);
    auto updateTheme = [&app](Qt::ColorScheme scheme) -> void {
        QString path = scheme != Qt::ColorScheme::Dark
                           ? ":/light/stylesheet.qss"
                           : ":/dark/stylesheet.qss";
        QFile file(path);
        if (file.open(QFile::ReadOnly | QFile::Text)) {
            QTextStream stream(&file);
            app.setStyleSheet(stream.readAll());
        }
    };
    updateTheme(QGuiApplication::styleHints()->colorScheme());
    QWidget::connect(QGuiApplication::styleHints(),
        &QStyleHints::colorSchemeChanged, &app, updateTheme);

    loadConfig();

    MainWindow window;
    window.show();
    window.setMinimumSize(768, 512);

    return app.exec();
}
