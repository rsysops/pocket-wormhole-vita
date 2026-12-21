// Port of app/src/main/java/xyz/znix/xftl/math/ConstPoint.kt (ConstPoint),
// ported up to the parent's commit in UPSTREAM_PORTED. See IPoint.h.
#pragma once

#include <cstddef>
#include <functional>
#include <string>

#include "engine/math/IPoint.h"

namespace xftl::math {

class ConstPoint : public IPoint {
public:
    constexpr ConstPoint(int x, int y) : IPoint(x, y) {}
    explicit constexpr ConstPoint(const IPoint &p) : IPoint(p.x, p.y) {}
    constexpr ConstPoint(const ConstPoint &) = default;
    ConstPoint &operator=(const ConstPoint &) = default;

    static const ConstPoint ZERO;

    // Equal to any IPoint at the same place
    bool equals(const IPoint &other) const override { return other.x == x && other.y == y; }

    int hashCode() const override { return pointHash(x, y); }

    std::string toString() const override {
        return "ConstPoint(x=" + std::to_string(x) + ", y=" + std::to_string(y) + ")";
    }

    // Kotlin's hashCode() for ConstPoint and Point: 31 * x + y, wrapping
    static int pointHash(int x, int y) { return int(31u * unsigned(x) + unsigned(y)); }
};

inline constexpr ConstPoint ConstPoint::ZERO{0, 0};

} // namespace xftl::math

// For std::unordered_map and std::unordered_set (Kotlin's HashMap, HashSet)
template <> struct std::hash<xftl::math::ConstPoint> {
    size_t operator()(const xftl::math::ConstPoint &p) const { return size_t(p.hashCode()); }
};
