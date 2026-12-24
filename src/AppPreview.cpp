#include <AppPreview.hpp>
#include <QFileInfo>
#include <QProcess>
#include <QPushButton>
#include <QtLogging>
#include <functional>

#include "ui_AppPreview.h"

AppPreview::AppPreview(std::shared_ptr<AppConfig> config, QWidget* parent)
    : config(config), QWidget(parent), ui(new Ui::AppPreview) {
    ui->setupUi(this);
    ui->title->setText(config->title);
    ui->description->setText(config->description);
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
    connect(ui->refresh, &QPushButton::clicked, this,
        [this](bool _checked) -> void { emit this->refresh(); });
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
            ui->version->setText("Installed version: " + *version);
        } else {
            ui->version->setText("Not installed");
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
    // TODO: add args
    process = exec(this->config->program, {}, [this]() {
        process = nullptr;
        updateControls();
    });
    updateControls();
}
