// Port of app/src/main/java/xyz/znix/xftl/math/Direction.kt (Direction),
// ported up to the parent's commit in UPSTREAM_PORTED. See IPoint.h.
//
// Kotlin's enum: eight objects, Direction::UP and so on, that can't be
// copied, so a Direction is a const Direction & (or a const Direction *
// for Kotlin's Direction?). == is the same object, as Kotlin's; ConstPoint
// and Point still equal a Direction at their place.
#pragma once

#include <array>
#include <string>

#include "engine/math/IPoint.h"

namespace xftl::math {

class Direction : public IPoint {
public:
    static const Direction UP;
    static const Direction UP_RIGHT;
    static const Direction RIGHT;
    static const Direction RIGHT_DOWN;
    static const Direction DOWN;
    static const Direction DOWN_LEFT;
    static const Direction LEFT;
    static const Direction LEFT_UP;

    // In degrees, clockwise, zero is up
    const int angle;

    // Kotlin's ordinal and name
    const int ordinal;
    const char *const name;

    Direction(const Direction &) = delete;
    Direction &operator=(const Direction &) = delete;

    const Direction &opposite() const;

    // Kotlin's values(): in the order above
    static const std::array<const Direction *, 8> &values();

    static const std::array<const Direction *, 4> CARDINALS;
    static const std::array<const Direction *, 4> DIAGONALS;

    // nullptr if no direction is at [point]
    static const Direction *fromPoint(const IPoint &point);

    /**
     * Finds the closest direction to an angle in degrees (where zero is up).
     */
    static const Direction &fromAngle(int angle);

    /**
     * Find the direction closest to that of an arbitrary vector.
     *
     * Returns UP for the input 0,0.
     *
     * (It returns DOWN, in Kotlin too: atan2(0, -0) is pi.)
     */
    static const Direction &bestFit(float deltaX, float deltaY);

    /**
     * Finds the direction closest to the vector running from [from] towards [to].
     */
    static const Direction &bestFit(const IPoint &from, const IPoint &to);

    bool equals(const IPoint &other) const override { return &other == this; }
    // Kotlin's is the object's identity hash: any number unique to it does
    int hashCode() const override { return ordinal; }
    std::string toString() const override { return name; }

private:
    constexpr Direction(int x, int y, int angle, int ordinal, const char *name)
        : IPoint(x, y), angle(angle), ordinal(ordinal), name(name) {}
    ~Direction() = default;
};

} // namespace xftl::math
