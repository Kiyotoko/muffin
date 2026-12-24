#pragma once

#include <QString>
#include <QStringList>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <vector>

struct AppConfig {
    QString name;
    QString title;
    QString description;
    std::optional<QString> program;
    std::optional<QStringList> args;
};

struct Config {
    QString maintainance;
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
