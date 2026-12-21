// Port of app/src/main/java/xyz/znix/xftl/math/ConstFPoint.kt (ConstFPoint),
// ported up to the parent's commit in UPSTREAM_PORTED. See FPoint.h.
#pragma once

#include "engine/math/FPoint.h"

namespace xftl::math {

class ConstFPoint : public FPoint {
public:
    ConstFPoint(float xf, float yf) : FPoint(xf, yf) {}
    explicit ConstFPoint(const IPoint &other) : FPoint(float(other.x), float(other.y)) {}
    // Kotlin's constructor(other: FPoint): it also takes a ConstFPoint, so it
    // is the copy constructor too
    ConstFPoint(const FPoint &other) : FPoint(other.xf(), other.yf()) {}
    ConstFPoint(const ConstFPoint &) = default;
    // Kotlin's var position: ConstFPoint gets a new one
    ConstFPoint &operator=(const ConstFPoint &) = default;

    ConstFPoint fConst() const { return *this; }

    static const ConstFPoint ZERO;

protected:
    const char *className() const override { return "ConstFPoint"; }
};

} // namespace xftl::math
