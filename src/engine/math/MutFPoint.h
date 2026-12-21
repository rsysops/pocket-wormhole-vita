// Port of app/src/main/java/xyz/znix/xftl/math/MutFPoint.kt (MutFPoint),
// ported up to the parent's commit in UPSTREAM_PORTED. See FPoint.h.
#pragma once

#include "engine/math/FPoint.h"

namespace xftl::math {

class MutFPoint : public FPoint {
public:
    MutFPoint(float xf, float yf) : FPoint(xf, yf) {}
    explicit MutFPoint(const IPoint &other) : FPoint(float(other.x), float(other.y)) {}
    explicit MutFPoint(const FPoint &other) : FPoint(other.xf(), other.yf()) {}
    MutFPoint(const MutFPoint &) = default;
    MutFPoint &operator=(const MutFPoint &) = default;

    // Kotlin's xf = and yf =
    void setXf(float xf) { setFloats(xf, yf()); }
    void setYf(float yf) { setFloats(xf(), yf); }

    void set(const IPoint &other) { setFloats(float(other.x), float(other.y)); }
    void set(const FPoint &other) { setFloats(other.xf(), other.yf()); }
    void set(float newX, float newY) { setFloats(newX, newY); }

    MutFPoint &operator*=(float value) {
        setFloats(xf() * value, yf() * value);
        return *this;
    }

protected:
    const char *className() const override { return "MutFPoint"; }
};

} // namespace xftl::math
