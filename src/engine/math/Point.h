// Port of app/src/main/java/xyz/znix/xftl/math/Point.kt (Point), ported up
// to the parent's commit in UPSTREAM_PORTED. See IPoint.h.
#pragma once

#include <string>

#include "engine/Kotlin.h"
#include "engine/math/ConstPoint.h"
#include "engine/math/IPoint.h"

namespace xftl::math {

// A data class in Kotlin: copy() is the copy constructor
class Point : public IPoint {
public:
    constexpr Point(int x, int y) : IPoint(x, y) {}
    explicit constexpr Point(const IPoint &point) : IPoint(point.x, point.y) {}
    constexpr Point(const Point &) = default;
    Point &operator=(const Point &) = default;

    // Equal to any IPoint at the same place
    bool equals(const IPoint &other) const override { return other.x == x && other.y == y; }

    int hashCode() const override { return ConstPoint::pointHash(x, y); }

    std::string toString() const override {
        return "Point(x=" + std::to_string(x) + ", y=" + std::to_string(y) + ")";
    }

    Point &operator+=(const IPoint &other) {
        x += other.x;
        y += other.y;
        return *this;
    }

    Point &operator-=(const IPoint &other) {
        x -= other.x;
        y -= other.y;
        return *this;
    }

    void add(int x, int y) {
        this->x += x;
        this->y += y;
    }

    void sub(int x, int y) { add(-x, -y); }

    void mult(int v) {
        x *= v;
        y *= v;
    }

    Point &operator*=(int v) {
        mult(v);
        return *this;
    }

    // Throws std::domain_error (Kotlin's ArithmeticException) if [v] is zero
    void divide(int v) {
        x = kt::divide(x, v);
        y = kt::divide(y, v);
    }

    // Throws std::domain_error (Kotlin's ArithmeticException) if [v] is zero
    void divideFloor(int v) {
        x = kt::floorDiv(x, v);
        y = kt::floorDiv(y, v);
    }

    void set(const IPoint &other) { set(other.x, other.y); }

    void set(int x, int y) {
        this->x = x;
        this->y = y;
    }
};

} // namespace xftl::math
