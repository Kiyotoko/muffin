#pragma once

#include <QColor>
#include <QRegularExpression>
#include <QString>
#include <rfl.hpp>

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
struct Reflector<QColor> {
    using ReflType = std::string;

    static QColor to(const ReflType& v) noexcept {
        return QColor(QString::fromStdString(v));
    }

    static ReflType from(const QColor& v) { return v.name().toStdString(); }
};

template <>
struct Reflector<QRegularExpression> {
    using ReflType = std::string;

    static QRegularExpression to(const ReflType& v) noexcept {
        return QRegularExpression(QString::fromStdString(v));
    }

    static ReflType from(const QRegularExpression& v) {
        return v.pattern().toStdString();
    }
};
}  // namespace rfl