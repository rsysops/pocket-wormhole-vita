// Port of app/src/main/java/xyz/znix/xftl/math/IPoint.kt (IPoint), ported up
// to the parent's commit in UPSTREAM_PORTED.
#include "engine/math/IPoint.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "engine/Kotlin.h"
#include "engine/math/ConstFPoint.h"
#include "engine/math/ConstPoint.h"

namespace xftl::math {

ConstPoint IPoint::constPoint() const { return ConstPoint(*this); }

ConstFPoint IPoint::fConst() const { return ConstFPoint(*this); }

ConstPoint IPoint::operator+(const IPoint &other) const { return ConstPoint(x + other.x, y + other.y); }

ConstPoint IPoint::operator-(const IPoint &other) const { return ConstPoint(x - other.x, y - other.y); }

ConstPoint IPoint::operator-() const { return ConstPoint(-x, -y); }

ConstPoint IPoint::operator*(const IPoint &other) const { return ConstPoint(x * other.x, y * other.y); }

ConstPoint IPoint::operator*(int other) const { return ConstPoint(x * other, y * other); }

ConstPoint IPoint::min(const IPoint &other) const {
    return ConstPoint(std::min(x, other.x), std::min(y, other.y));
}

ConstPoint IPoint::abs() const { return ConstPoint(std::abs(x), std::abs(y)); }

int IPoint::distTo(int otherX, int otherY) const {
    // In floats, as Kotlin's sqrt(Float)
    return kt::roundToInt(std::sqrt(float(distToSq(otherX, otherY))));
}

ConstPoint IPoint::divideTruncate(float n) const {
    return ConstPoint(kt::toInt(float(x) / n), kt::toInt(float(y) / n));
}

ConstPoint IPoint::divideTruncate(const IPoint &other) const {
    return ConstPoint(kt::divide(x, other.x), kt::divide(y, other.y));
}

} // namespace xftl::math
