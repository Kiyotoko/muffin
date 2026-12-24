#include <AppPreview.hpp>
#include <QFileInfo>
#include <QFont>
#include <QIcon>
#include <QProcess>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QtLogging>
#include <functional>
#include <initializer_list>

#include "ui_AppPreview.h"

AppPreview::AppPreview(std::shared_ptr<AppConfig> config, QWidget* parent)
    : config(config), QWidget(parent), ui(new Ui::AppPreview) {
    ui->setupUi(this);

    ui->title->setText(config->title);
    ui->title->setWordWrap(true);
    QFont font("Segoe UI", 20);
    ui->title->setFont(font);

    QFont italic("Segoe UI", 11, -1, true);
    ui->version->setFont(italic);

    ui->description->setText(config->description);
    ui->description->setWordWrap(true);
    ui->description->setTextFormat(Qt::MarkdownText);

    connect(ui->start, &QPushButton::clicked, this,
        [this](bool _checked) -> void { this->start(); });
    connect(ui->stop, &QPushButton::clicked, this,
        [this](bool _checked) -> void { this->stop(); });
    connect(ui->install, &QPushButton::clicked, this,
        [this](bool _checked) -> void { this->install(); });
    connect(ui->update, &QPushButton::clicked, this,
        [this](bool _checked) -> void { this->update(); });
    connect(ui->remove, &QPushButton::clicked, this,
        [this](bool _checked) -> void { this->remove(); });

    auto updateTheme = [this](Qt::ColorScheme scheme) -> void {
        struct ThemeIcon {
            QPushButton* button;
            QString dark;
            QString light;
        };
        for (ThemeIcon themeIcon : std::initializer_list<ThemeIcon>{
                 {this->ui->start, ":/assets/icons/dark/play.svg",
                     ":/assets/icons/light/play.svg"},
                 {this->ui->stop, ":/assets/icons/dark/stop.svg",
                     ":/assets/icons/light/stop.svg"},
                 {this->ui->install, ":/assets/icons/dark/install.svg",
                     ":/assets/icons/light/install.svg"},
                 {this->ui->update, ":/assets/icons/dark/update.svg",
                     ":/assets/icons/light/update.svg"},
                 {this->ui->remove, ":/assets/icons/dark/delete.svg",
                     ":/assets/icons/light/delete.svg"},
             }) {
            QString path = (scheme != Qt::ColorScheme::Dark) ? themeIcon.light
                                                             : themeIcon.dark;
            QIcon icon(path);
            themeIcon.button->setIcon(icon);
        }
    };
    updateTheme(QGuiApplication::styleHints()->colorScheme());
    QWidget::connect(QGuiApplication::styleHints(),
        &QStyleHints::colorSchemeChanged, this, updateTheme);
    find();
}

AppPreview::~AppPreview() { delete ui; }

void AppPreview::find() {
    for (auto package : getPackagesLock().get()->package) {
        if (package->name.value() == config->name) {
            this->package = std::optional{package};
            updateControls();
            return;
        }
    }
    package = std::nullopt;
    updateControls();
}

void AppPreview::updateControls() {
    ui->start->setVisible(canStart());
    ui->stop->setVisible(canStop());
    ui->install->setVisible(canInstall());
    ui->update->setVisible(canUpdate());
    ui->remove->setVisible(canRemove());

    ui->version->setText("");
    if (auto pkg = package) {
        if (auto version = (*pkg)->installedVersion.value()) {
            ui->version->setText("Installed Version: " + *version);
        } else {
            ui->version->setText("Not Installed");
        }
    }
}

QProcess* AppPreview::exec(const QString& program, const QStringList& args,
    std::function<void()> onFinished) {
    if (!QFileInfo::exists(program)) {
        qWarning() << "Program not found, not executing";
        return nullptr;
    }

    auto* process = new QProcess();

    QObject::connect(process, &QProcess::finished, this,
        [this, process, onFinished](
            int exitCode, QProcess::ExitStatus _status) {
            qDebug() << "Program exited with code:" << exitCode;
            qDebug() << "Output Stream:" << process->readAllStandardOutput();
            qDebug() << "Error Stream:" << process->readAllStandardError();

            if (onFinished) {
                onFinished();
            }

            process->deleteLater();
        });

    process->start(program, args);

    return process;
}

void AppPreview::update() {
    exec(getConfigLock().get()->maintainance,
        {"update", "--accept-licenses", "--default-answer", "--confirm-command",
            this->config->name},
        [this]() { emit refresh(); });
}

void AppPreview::install() {
    exec(getConfigLock().get()->maintainance,
        {"install", "--accept-licenses", "--default-answer",
            "--confirm-command", this->config->name},
        [this]() { emit refresh(); });
}

void AppPreview::remove() {
    exec(getConfigLock().get()->maintainance,
        {"remove", "--accept-licenses", "--default-answer", "--confirm-command",
            this->config->name},
        [this]() { emit refresh(); });
}

void AppPreview::stop() {
    if (!process) return;

    process->terminate();

    if (!process->waitForFinished(3000)) process->kill();

    process = nullptr;
    updateControls();
}

void AppPreview::start() {
    if (auto program = this->config->program) {
        auto args = this->config->args;
        process =
            exec(*program, args.has_value() ? *args : QStringList(), [this]() {
                process = nullptr;
                updateControls();
            });
        updateControls();
    }
}
