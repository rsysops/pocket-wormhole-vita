// Port of app/src/main/java/xyz/znix/xftl/math/IPoint.kt (IPoint), ported up
// to the parent's commit in UPSTREAM_PORTED.
//
// The parent's points in C++ (docs/PORTING.md):
// - x and y are fields of IPoint, so Kotlin's p.x reads and writes as p.x.
//   Nothing stops writing a ConstPoint's: it's a value, copied, so no one
//   else sees it change. An FPoint's are kept from its floats: never write
//   them (FPoint.h);
// - equals(), hashCode() and toString() are virtual, as Kotlin's (their
//   rules differ by type); == calls equals() on its left side, as Kotlin;
// - Kotlin's "const" (a C++ keyword) is constPoint();
// - an IPoint parameter is a const IPoint &, an IPoint result a ConstPoint
//   (by value). A stored IPoint is a ConstPoint, unless the Kotlin code
//   needs to see the point change later;
// - an IPoint is never deleted through an IPoint *: its destructor is
//   protected, and not virtual, so the points can be constexpr.
// RoomPoint isn't ported yet (it needs Room).
#pragma once

#include <string>

namespace xftl::math {

class ConstPoint;
class ConstFPoint;

class IPoint {
public:
    int x;
    int y;

    bool isVertical() const { return x == 0 && y != 0; }
    bool isHorizontal() const { return x != 0 && y == 0; }
    bool isZero() const { return x == 0 && y == 0; }
    bool isDiagonal() const { return x != 0 && y != 0; }
    bool isCardinal() const { return !isZero() && (x == 0 || y == 0); }

    ConstPoint constPoint() const;
    ConstFPoint fConst() const;

    ConstPoint operator+(const IPoint &other) const;
    ConstPoint operator-(const IPoint &other) const;
    ConstPoint operator-() const;
    ConstPoint operator*(const IPoint &other) const;
    ConstPoint operator*(int other) const;

    /**
     * Return a point where the X and Y are the minimum value between this and the [other] point.
     */
    ConstPoint min(const IPoint &other) const;

    /**
     * Return this point, but with it's X and Y coordinates each with their sign inverted if they are negative.
     */
    ConstPoint abs() const;

    /**
     * Compare two points, matching if they have the same X or Y, regardless of their type
     */
    bool posEq(const IPoint &other) const { return x == other.x && y == other.y; }
    bool posEq(int otherX, int otherY) const { return x == otherX && y == otherY; }

    int distToSq(const IPoint &other) const { return distToSq(other.x, other.y); }
    int distToSq(int otherX, int otherY) const {
        int dx = otherX - x;
        int dy = otherY - y;
        return dx * dx + dy * dy;
    }

    int distTo(const IPoint &other) const { return distTo(other.x, other.y); }
    int distTo(int otherX, int otherY) const;

    ConstPoint divideTruncate(float n) const;
    // Throws std::domain_error (Kotlin's ArithmeticException) if a
    // coordinate of [other] is zero
    ConstPoint divideTruncate(const IPoint &other) const;

    /**
     * Returns true if this position is contained within the rectangle
     * denoted by a given position/size pair.
     */
    bool containedInBox(const IPoint &pos, const IPoint &size) const {
        return pos.x <= x && pos.y <= y && x < pos.x + size.x && y < pos.y + size.y;
    }

    // Kotlin's equals(), hashCode() and toString()
    virtual bool equals(const IPoint &other) const = 0;
    virtual int hashCode() const = 0;
    virtual std::string toString() const = 0;

protected:
    constexpr IPoint(int x, int y) : x(x), y(y) {}
    constexpr IPoint(const IPoint &) = default;
    IPoint &operator=(const IPoint &) = default;
    ~IPoint() = default;
};

inline bool operator==(const IPoint &a, const IPoint &b) { return a.equals(b); }
inline bool operator!=(const IPoint &a, const IPoint &b) { return !a.equals(b); }

} // namespace xftl::math
