#pragma once

#include <QString>
#include <rfl.hpp>
#include <vector>

namespace rfl {
template <>
struct Reflector<QString> {
    using ReflType = std::string;

    static QString to(const ReflType& v) noexcept {
        return QString::fromStdString(v);
    }

    static ReflType from(const QString& v) { return v.toStdString(); }
};

template <>
struct Reflector<QStringList> {
    using ReflType = std::vector<std::string>;

    static QStringList to(const ReflType& v) noexcept {
        QStringList list;
        for (auto string : v) {
            list << QString::fromStdString(string);
        }
        return list;
    }

    static ReflType from(const QStringList& v) {
        std::vector<std::string> vec;
        for (auto string : v) {
            vec.push_back(string.toStdString());
        }
        return vec;
    }
};
}  // namespace rfl