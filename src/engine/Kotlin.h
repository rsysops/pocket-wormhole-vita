// What Kotlin's standard library (and the JVM) does differently from C++,
// where the port needs Kotlin's behaviour. Not a port of a parent file.
#pragma once

#include <climits>
#include <cmath>
#include <stdexcept>

namespace xftl::kt {

// kotlin.math.PI (newlib has no M_PI in C++17)
inline constexpr double PI = 3.141592653589793;

// Float.toInt() and Double.toInt(): towards zero, NaN is 0, and out of
// range values saturate (a C++ cast is undefined there)
inline int toInt(double v) {
    if (std::isnan(v))
        return 0;
    if (v >= double(INT_MAX))
        return INT_MAX;
    if (v <= double(INT_MIN))
        return INT_MIN;
    return int(v);
}

// Float.roundToInt() and Double.roundToInt(): half up (Math.round),
// saturating; NaN throws (IllegalArgumentException)
inline int roundToInt(double v) {
    if (std::isnan(v))
        throw std::invalid_argument("Cannot round NaN value.");
    return toInt(std::floor(v + 0.5));
}

// Int division: by zero throws std::domain_error (ArithmeticException), and MIN_VALUE / -1
// wraps to MIN_VALUE (both undefined in C++)
inline int divide(int a, int b) {
    if (b == 0)
        throw std::domain_error("/ by zero");
    if (a == INT_MIN && b == -1)
        return INT_MIN;
    return a / b;
}

// Math.floorDiv
inline int floorDiv(int a, int b) {
    int q = divide(a, b);
    // b == -1 leaves no remainder (and INT_MIN % -1 is undefined)
    if (b != -1 && a % b != 0 && ((a < 0) != (b < 0)))
        q--;
    return q;
}

} // namespace xftl::kt
