#pragma once

#include <QColor>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QString>
#include <QStyleHints>
#include <memory>
#include <mutex>
#include <rfl/Rename.hpp>
#include <shared_mutex>
#include <vector>

/** Theme config for a single color schema. */
struct ThemeConfig {
    /** Background color when a value is invalid. */
    QColor invalid;
    /** Background color when a value is error. */
    QColor error;
    /** Background color when a value is ok. */
    QColor ok;
};

/** Light and dark color schema. */
struct ThemesConfig {
    ThemeConfig light;
    ThemeConfig dark;

    /** Checks if dark mode is on. */
    static bool isDarkMode() {
        auto colorScheme = QGuiApplication::styleHints()->colorScheme();
        return colorScheme == Qt::ColorScheme::Dark;
    }

    /**
     * Gets the current color schema. If the schema is unknown, light is
     * returned instead.
     */
    const ThemeConfig& getActive() const {
        return ThemesConfig::isDarkMode() ? dark : light;
    }
};

struct AppConfig {
    QString name;
    QString title;
    QString description;
    QString program;
    std::vector<QString> args;
};

/** Config that gets parsed from `config.toml`. */
struct Config {
    QString maintainance;
    /** Themes config, defines light and dark colors. */
    ThemesConfig themes;
    /** List of all forms. */
    std::vector<std::shared_ptr<AppConfig>> apps;
};

class ConfigLock {
   public:
    ConfigLock() : config(std::make_shared<Config>()) {}

    /** Gets the pointer for the current config. */
    std::shared_ptr<const Config> get() const {
        // Multiple thread can read.
        std::shared_lock lock(mutex);
        return config;
    }

    /** Sets the current config. */
    void set(Config config) {
        auto newConfig = std::make_shared<Config>(std::move(config));
        // Only one thread can write.
        std::unique_lock lock(mutex);
        this->config = std::move(newConfig);
    }

    /** Background style for the invalid status. */
    QString cssInvalid() {
        auto color = get()->themes.getActive().invalid;
        return QString("background: %1;").arg(color.name());
    }

    /** Background style for the error status. */
    QString cssError() {
        auto color = get()->themes.getActive().error;
        return QString("background: %1;").arg(color.name());
    }

    /** Background style for the ok status. */
    QString cssOk() {
        auto color = get()->themes.getActive().ok;
        return QString("background: %1;").arg(color.name());
    }

   private:
    /** Mutex for locking the config. This is required for thread savety. */
    mutable std::shared_mutex mutex;

    /** Pointer to the used config. */
    std::shared_ptr<const Config> config;
};

/**
 * Returns a lock to the static config. This config is shared between threads
 * and compilation units.
 */
inline ConfigLock& getConfigLock() {
    static ConfigLock config;
    return config;
}
