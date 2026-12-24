#include <AppButton.hpp>
#include <Config.hpp>
#include <MainWindow.hpp>
#include <Packages.hpp>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QProcess>
#include <QPushButton>
#include <QStyleHints>
#include <QtLogging>
#include <Reflector.hpp>
#include <initializer_list>
#include <rfl/xml.hpp>

#include "ui_MainWindow.h"

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);

    ui->gridLayout->setColumnStretch(0, 1);
    ui->gridLayout->setColumnStretch(1, 4);
    ui->centralwidget->setMinimumSize(240, 160);
    for (auto config : getConfigLock().get()->apps) {
        qDebug() << "Creating app:" << config->name;

        auto button = new AppButton(config);
        connect(button, &AppButton::select, this, &MainWindow::select);
        ui->apps->addWidget(button);

        auto preview = new AppPreview(config);
        connect(preview, &AppPreview::refresh, this, &MainWindow::refresh);
        connect(this, &MainWindow::find, preview, &AppPreview::find);
        auto index = ui->preview->addWidget(preview);
        previews.insert(config->name, index);
    }
    ui->apps->addStretch();

    connect(ui->refresh, &QPushButton::clicked, this,
        [this](bool _checked) -> void { this->refresh(); });
    connect(ui->theme, &QPushButton::clicked, this,
        [this](bool _checked) -> void { this->toggleTheme(); });
    auto updateTheme = [this](Qt::ColorScheme scheme) -> void {
        struct ThemeIcon {
            QPushButton* button;
            QString dark;
            QString light;
        };
        for (ThemeIcon themeIcon : std::initializer_list<ThemeIcon>{
                 {this->ui->refresh, ":/assets/icons/dark/refresh.svg",
                     ":/assets/icons/light/refresh.svg"},
                 {this->ui->theme, ":/assets/icons/light_mode.svg",
                     ":/assets/icons/dark_mode.svg"}}) {
            QString path = (scheme != Qt::ColorScheme::Dark) ? themeIcon.light
                                                             : themeIcon.dark;
            QIcon icon(path);
            themeIcon.button->setIcon(icon);
        }
    };
    updateTheme(QGuiApplication::styleHints()->colorScheme());
    QWidget::connect(QGuiApplication::styleHints(),
        &QStyleHints::colorSchemeChanged, this, updateTheme);

    refresh();
}

MainWindow::~MainWindow() { delete ui; }

void MainWindow::toggleTheme() {
    auto scheme = QGuiApplication::styleHints()->colorScheme();
    QGuiApplication::styleHints()->setColorScheme(
        scheme != Qt::ColorScheme::Dark ? Qt::ColorScheme::Dark
                                        : Qt::ColorScheme::Light);
}

void MainWindow::select(const QString& name) {
    if (previews.contains(name)) {
        auto index = previews[name];
        ui->preview->setCurrentIndex(index);
    }
}

void MainWindow::refresh() {
    QString path = getConfigLock().get()->maintainance;
    // QCoreApplication::applicationDirPath() + ;
    if (QFileInfo(path).exists()) {
        QProcess* process = new QProcess();

        process->start(path, {"search", "-g", "ifw.*=false"});

        QObject::connect(process, &QProcess::finished, process,
            [this, process](int exitCode, QProcess::ExitStatus status) {
                qDebug() << "Programm exited with code:" << exitCode;

                auto output = process->readAllStandardOutput();

                qDebug() << "Output Stream:" << output;
                qDebug() << "Error Stream:" << process->readAllStandardError();
                process->deleteLater();

                auto result = rfl::xml::read<Packages>(output);
                if (!result) {
                    qCritical()
                        << "XML parsing failed:" << result.error().what();
                    return;
                }

                auto packages = result.value();
                getPackagesLock().set(packages);
                emit this->find();
            });
    } else {
        qWarning() << "Program" << path << "not found, not executing";
    }
}
