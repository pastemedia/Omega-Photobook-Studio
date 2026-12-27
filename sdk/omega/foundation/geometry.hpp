// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

namespace omega {

// Four explicit coordinate spaces per ADR-002.
struct DocumentCoord {
    double x = 0.0;
    double y = 0.0;
};

struct LayerCoord {
    double x = 0.0;
    double y = 0.0;
};

struct ViewportCoord {
    double x = 0.0;
    double y = 0.0;
};

struct DeviceCoord {
    int32_t x = 0;
    int32_t y = 0;
};

struct Rect2d {
    double x = 0.0;
    double y = 0.0;
    double w = 0.0;
    double h = 0.0;

    [[nodiscard]] bool empty() const noexcept { return w <= 0.0 || h <= 0.0; }
    [[nodiscard]] double right() const noexcept { return x + w; }
    [[nodiscard]] double bottom() const noexcept { return y + h; }
    [[nodiscard]] bool intersects(const Rect2d& other) const noexcept;
    [[nodiscard]] Rect2d united(const Rect2d& other) const noexcept;
};

enum class PhysicalUnit : uint8_t { Millimeters, Inches, Points, Pixels };

struct PhysicalSize {
    double width = 0.0;
    double height = 0.0;
    PhysicalUnit unit = PhysicalUnit::Millimeters;
};

struct PixelSize {
    int64_t width = 0;
    int64_t height = 0;
};

struct TileKey {
    int32_t tx = 0;
    int32_t ty = 0;

    bool operator==(const TileKey& other) const noexcept {
        return tx == other.tx && ty == other.ty;
    }
};

struct TileKeyHash {
    std::size_t operator()(const TileKey& k) const noexcept {
        const uint64_t a = static_cast<uint64_t>(static_cast<uint32_t>(k.tx));
        const uint64_t b = static_cast<uint64_t>(static_cast<uint32_t>(k.ty));
        uint64_t h = (a << 32U) ^ b;
        h ^= h >> 30U;
        h *= 0xbf58476d1ce4e5b9ULL;
        h ^= h >> 27U;
        h *= 0x94d049bb133111ebULL;
        h ^= h >> 31U;
        return static_cast<std::size_t>(h);
    }
};

// Double-precision 3x3 affine matrix:
// [ a  b  tx ]
// [ c  d  ty ]
// [ 0  0   1 ]
struct Transform2d {
    double a = 1.0;
    double b = 0.0;
    double c = 0.0;
    double d = 1.0;
    double tx = 0.0;
    double ty = 0.0;

    static Transform2d identity() noexcept { return Transform2d{}; }
    static Transform2d translate(double dx, double dy) noexcept;
    static Transform2d scale(double sx, double sy) noexcept;
    static Transform2d rotate(double radians) noexcept;

    [[nodiscard]] Transform2d compose(const Transform2d& next) const noexcept;
    [[nodiscard]] std::optional<Transform2d> invert() const noexcept;
    [[nodiscard]] DocumentCoord map_point(double x, double y) const noexcept;
    [[nodiscard]] Rect2d map_rect(const Rect2d& rect) const noexcept;
};

double to_pixels(double value, PhysicalUnit unit, double dpi) noexcept;

} // namespace omega
