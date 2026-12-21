// Port of app/src/main/java/xyz/znix/xftl/math/FPoint.kt and
// ConstFPoint.kt, ported up to the parent's commit in UPSTREAM_PORTED.
#include "engine/math/FPoint.h"

#include <cstdint>
#include <functional>

#include "engine/math/ConstFPoint.h"

namespace xftl::math {

const ConstFPoint ConstFPoint::ZERO{0.0f, 0.0f};

ConstFPoint FPoint::operator+(const FPoint &other) const {
    return ConstFPoint(m_xf + other.m_xf, m_yf + other.m_yf);
}

ConstFPoint FPoint::operator-(const FPoint &other) const {
    return ConstFPoint(m_xf - other.m_xf, m_yf - other.m_yf);
}

// Kotlin's is the object's identity hash
int FPoint::hashCode() const { return int(std::hash<const void *>()(this)); }

std::string FPoint::toString() const {
    return std::string(className()) + "(xf=" + std::to_string(m_xf) + ", yf=" + std::to_string(m_yf) + ")";
}

} // namespace xftl::math
