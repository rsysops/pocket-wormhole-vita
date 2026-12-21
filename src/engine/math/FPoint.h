// Port of app/src/main/java/xyz/znix/xftl/math/FPoint.kt (FPoint), ported up
// to the parent's commit in UPSTREAM_PORTED. See IPoint.h.
//
// An FPoint is an IPoint whose x and y are its floats made Int (toward zero),
// as Kotlin's. They are kept with the floats, which are only read and set
// through xf(), yf() and MutFPoint's setters: never write an FPoint's x or y.
// Kotlin's position.xf += d is position.setXf(position.xf() + d).
//
// The FPoints don't override Kotlin's equals() and hashCode(): == is the same
// object, as Kotlin's.
#pragma once

#include <cmath>
#include <string>

#include "engine/Kotlin.h"
#include "engine/math/IPoint.h"

namespace xftl::math {

class ConstFPoint;

class FPoint : public IPoint {
public:
    float xf() const { return m_xf; }
    float yf() const { return m_yf; }

    float fLengthSq() const { return m_xf * m_xf + m_yf * m_yf; }
    float fLength() const { return std::sqrt(fLengthSq()); }

    // IPoint's + and - are still there for an IPoint that isn't an FPoint
    using IPoint::operator+;
    using IPoint::operator-;
    ConstFPoint operator+(const FPoint &other) const;
    ConstFPoint operator-(const FPoint &other) const;

    float dot(const IPoint &other) const { return m_xf * float(other.x) + m_yf * float(other.y); }
    float dot(const FPoint &other) const { return m_xf * other.m_xf + m_yf * other.m_yf; }

    bool equals(const IPoint &other) const override { return &other == this; }
    int hashCode() const override;
    // Not Kotlin's (the class name and hash): its floats
    std::string toString() const override;

protected:
    FPoint(float xf, float yf) : IPoint(kt::toInt(xf), kt::toInt(yf)), m_xf(xf), m_yf(yf) {}
    FPoint(const FPoint &) = default;
    FPoint &operator=(const FPoint &) = default;
    ~FPoint() = default;

    void setFloats(float xf, float yf) {
        m_xf = xf;
        m_yf = yf;
        x = kt::toInt(xf);
        y = kt::toInt(yf);
    }

    virtual const char *className() const = 0;

private:
    float m_xf;
    float m_yf;
};

} // namespace xftl::math
