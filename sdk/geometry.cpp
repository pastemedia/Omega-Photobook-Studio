// SPDX-License-Identifier: GPL-3.0-or-later
#include "omega/foundation/geometry.hpp"

#include <algorithm>
#include <cmath>

namespace omega {

bool Rect2d::intersects(const Rect2d& other) const noexcept {
    if (empty() || other.empty()) {
        return false;
    }
    return !(other.x >= right() || other.right() <= x || other.y >= bottom() || other.bottom() <= y);
}

Rect2d Rect2d::united(const Rect2d& other) const noexcept {
    if (empty()) {
        return other;
    }
    if (other.empty()) {
        return *this;
    }
    const double min_x = std::min(x, other.x);
    const double min_y = std::min(y, other.y);
    const double max_x = std::max(right(), other.right());
    const double max_y = std::max(bottom(), other.bottom());
    return Rect2d{min_x, min_y, max_x - min_x, max_y - min_y};
}

Transform2d Transform2d::translate(double dx, double dy) noexcept {
    Transform2d t;
    t.tx = dx;
    t.ty = dy;
    return t;
}

Transform2d Transform2d::scale(double sx, double sy) noexcept {
    Transform2d t;
    t.a = sx;
    t.d = sy;
    return t;
}

Transform2d Transform2d::rotate(double radians) noexcept {
    const double cs = std::cos(radians);
    const double sn = std::sin(radians);
    Transform2d t;
    t.a = cs;
    t.b = -sn;
    t.c = sn;
    t.d = cs;
    return t;
}

Transform2d Transform2d::compose(const Transform2d& next) const noexcept {
    // Applies *this first, then next: next * (*this)
    Transform2d r;
    r.a = next.a * a + next.b * c;
    r.b = next.a * b + next.b * d;
    r.c = next.c * a + next.d * c;
    r.d = next.c * b + next.d * d;
    r.tx = next.a * tx + next.b * ty + next.tx;
    r.ty = next.c * tx + next.d * ty + next.ty;
    return r;
}

std::optional<Transform2d> Transform2d::invert() const noexcept {
    const double det = a * d - b * c;
    if (std::abs(det) < 1e-12) {
        return std::nullopt;
    }
    const double inv_det = 1.0 / det;
    Transform2d inv;
    inv.a = d * inv_det;
    inv.b = -b * inv_det;
    inv.c = -c * inv_det;
    inv.d = a * inv_det;
    inv.tx = (b * ty - d * tx) * inv_det;
    inv.ty = (c * tx - a * ty) * inv_det;
    return inv;
}

DocumentCoord Transform2d::map_point(double x, double y) const noexcept {
    return DocumentCoord{a * x + b * y + tx, c * x + d * y + ty};
}

Rect2d Transform2d::map_rect(const Rect2d& rect) const noexcept {
    const DocumentCoord p0 = map_point(rect.x, rect.y);
    const DocumentCoord p1 = map_point(rect.right(), rect.y);
    const DocumentCoord p2 = map_point(rect.x, rect.bottom());
    const DocumentCoord p3 = map_point(rect.right(), rect.bottom());
    const double min_x = std::min({p0.x, p1.x, p2.x, p3.x});
    const double max_x = std::max({p0.x, p1.x, p2.x, p3.x});
    const double min_y = std::min({p0.y, p1.y, p2.y, p3.y});
    const double max_y = std::max({p0.y, p1.y, p2.y, p3.y});
    return Rect2d{min_x, min_y, max_x - min_x, max_y - min_y};
}

double to_pixels(double value, PhysicalUnit unit, double dpi) noexcept {
    switch (unit) {
    case PhysicalUnit::Pixels:
        return value;
    case PhysicalUnit::Inches:
        return value * dpi;
    case PhysicalUnit::Millimeters:
        return (value / 25.4) * dpi;
    case PhysicalUnit::Points:
        return (value / 72.0) * dpi;
    }
    return value;
}

} // namespace omega
