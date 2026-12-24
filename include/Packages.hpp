#pragma once

#include <QColor>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QString>
#include <QStyleHints>
#include <memory>
#include <mutex>
#include <optional>
#include <rfl/Attribute.hpp>
#include <rfl/Rename.hpp>
#include <shared_mutex>
#include <vector>

struct Package {
    rfl::Attribute<QString> name;
    rfl::Attribute<QString> displayname;
    rfl::Attribute<QString> version;
    rfl::Attribute<std::optional<QString>> installedVersion;
};

/** Config that gets parsed from `config.toml`. */
struct Packages {
    /** List of all forms. */
    std::vector<std::shared_ptr<Package>> package;
};

class PackagesLock {
   public:
    PackagesLock() : packages(std::make_shared<Packages>()) {}

    /** Gets the pointer for the current config. */
    std::shared_ptr<const Packages> get() const {
        // Multiple thread can read.
        std::shared_lock lock(mutex);
        return packages;
    }

    /** Sets the current config. */
    void set(Packages packages) {
        auto newPackages = std::make_shared<Packages>(std::move(packages));
        // Only one thread can write.
        std::unique_lock lock(mutex);
        this->packages = std::move(newPackages);
    }

   private:
    /** Mutex for locking the config. This is required for thread savety. */
    mutable std::shared_mutex mutex;

    std::shared_ptr<const Packages> packages;
};

inline PackagesLock& getPackagesLock() {
    static PackagesLock packages;
    return packages;
}
