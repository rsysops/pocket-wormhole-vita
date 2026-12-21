// Port of app/src/main/java/xyz/znix/xftl/math/Direction.kt (Direction),
// ported up to the parent's commit in UPSTREAM_PORTED.
#include "engine/math/Direction.h"

#include <cmath>

#include "engine/Kotlin.h"

namespace xftl::math {

// constexpr constructors: these are set before any other static is made
const Direction Direction::UP(0, -1, 0, 0, "UP");
const Direction Direction::UP_RIGHT(1, -1, 45, 1, "UP_RIGHT");
const Direction Direction::RIGHT(1, 0, 90, 2, "RIGHT");
const Direction Direction::RIGHT_DOWN(1, 1, 135, 3, "RIGHT_DOWN");
const Direction Direction::DOWN(0, 1, 180, 4, "DOWN");
const Direction Direction::DOWN_LEFT(-1, 1, 225, 5, "DOWN_LEFT");
const Direction Direction::LEFT(-1, 0, 270, 6, "LEFT");
const Direction Direction::LEFT_UP(-1, -1, 315, 7, "LEFT_UP");

const std::array<const Direction *, 4> Direction::CARDINALS = {&UP, &DOWN, &LEFT, &RIGHT};
const std::array<const Direction *, 4> Direction::DIAGONALS = {&UP_RIGHT, &DOWN_LEFT, &RIGHT_DOWN, &LEFT_UP};

const std::array<const Direction *, 8> &Direction::values() {
    static const std::array<const Direction *, 8> VALUES = {
        &UP, &UP_RIGHT, &RIGHT, &RIGHT_DOWN, &DOWN, &DOWN_LEFT, &LEFT, &LEFT_UP,
    };
    return VALUES;
}

const Direction &Direction::opposite() const {
    // Four places round, as Kotlin's when
    return *values()[(ordinal + 4) % 8];
}

const Direction *Direction::fromPoint(const IPoint &point) {
    if (const Direction *direction = dynamic_cast<const Direction *>(&point))
        return direction;

    for (const Direction *p : values()) {
        if (p->posEq(point))
            return p;
    }

    return nullptr;
}

const Direction &Direction::fromAngle(int angle) {
    // If we divide the angle by 45 degrees, we get the direction
    // where each direction covers its angle until the next one.
    // Since we want to find the closest angle (eg, 44 degrees
    // should be UP_RIGHT rather than UP) we have to add 45/2=22.
    // Do this before taking the modulo, so values between 315 and zero
    // wrap around correctly.
    // (In unsigned, so it wraps as Kotlin's Int at INT_MAX.)
    int moduloAngle = int(unsigned(angle) + 22u) % 360;

    // Unfortunately, the rem function leaves negative numbers in.
    if (moduloAngle < 0)
        moduloAngle += 360;

    int id = moduloAngle / 45;
    return *values()[id];
}

const Direction &Direction::bestFit(float deltaX, float deltaY) {
    // Find the angle in radians. Note we flip the x,y around (atan2
    // takes the arguments in the y,x order since it effectively performs y/x).
    // We need an angle of zero to point upwards, rather than right, and then
    // positive should be clockwise.
    // (As Kotlin's: atan2 in doubles made a float, then the rest in doubles.
    // And 0,0 gives DOWN, not UP: -0f makes atan2 give pi.)
    double angle = double(float(std::atan2(double(deltaX), double(-deltaY)))) / kt::PI * 180;

    return fromAngle(kt::toInt(angle));
}

const Direction &Direction::bestFit(const IPoint &from, const IPoint &to) {
    return bestFit(float(to.x) - float(from.x), float(to.y) - float(from.y));
}

} // namespace xftl::math
