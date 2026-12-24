#include <AppButton.hpp>
#include <QPushButton>
#include <QtLogging>

#include "ui_AppButton.h"

AppButton::AppButton(std::shared_ptr<AppConfig> config, QWidget* parent)
    : config(config), QWidget(parent), ui(new Ui::AppButton) {
    ui->setupUi(this);
    ui->appButton->setText(config->title);
    connect(ui->appButton, &QPushButton::clicked, this,
        [this](
            bool _checked) -> void { emit this->select(this->config->name); });
}

AppButton::~AppButton() { delete ui; }
