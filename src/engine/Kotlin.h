// What Kotlin's standard library (and the JVM) does differently from C++,
// where the port needs Kotlin's behaviour. Not a port of a parent file.
#pragma once

#include <climits>
#include <cmath>
#include <optional>
#include <stdexcept>
#include <string>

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

// kotlin.math.min(Float, Float), as Java's Math.min: NaN wins, and -0 is
// less than 0
inline float min(float a, float b) {
    if (std::isnan(a))
        return a;
    if (a == 0.0f && b == 0.0f && std::signbit(b))
        return b;
    return a <= b ? a : b;
}

// String.toIntOrNull(): an optional + or -, then decimal digits, in range.
// (Kotlin also takes non-ASCII digits, such as Arabic-Indic ones: not here.)
inline std::optional<int> toIntOrNull(const std::string &s) {
    size_t i = 0;
    bool negative = false;
    if (!s.empty() && (s[0] == '+' || s[0] == '-')) {
        negative = s[0] == '-';
        i = 1;
    }
    if (i == s.size())
        return std::nullopt;
    long long value = 0;
    for (; i < s.size(); i++) {
        if (s[i] < '0' || s[i] > '9')
            return std::nullopt;
        value = value * 10 + (s[i] - '0');
        if (value > 1LL + INT_MAX)
            return std::nullopt;
    }
    if (negative)
        value = -value;
    if (value < INT_MIN || value > INT_MAX)
        return std::nullopt;
    return int(value);
}

// Kotlin's Char is a UTF-16 code unit, and a String is made of them: code
// that walks a String's Chars (for (ch in text)) walks this, made from the
// UTF-8 std::string. A character past U+FFFF is two Chars, as in Kotlin; a
// malformed sequence is one U+FFFD, as Java's decoder makes it.
using Char = char16_t;

inline std::u16string utf16(const std::string &utf8) {
    std::u16string out;
    out.reserve(utf8.size());
    size_t i = 0, n = utf8.size();
    while (i < n) {
        unsigned char c = (unsigned char)utf8[i];
        if (c < 0x80) {
            out += char16_t(c);
            i++;
            continue;
        }
        int len;
        char32_t cp, min;
        if (c >= 0xc2 && c <= 0xdf) {
            len = 2, cp = c & 0x1f, min = 0x80;
        } else if (c >= 0xe0 && c <= 0xef) {
            len = 3, cp = c & 0x0f, min = 0x800;
        } else if (c >= 0xf0 && c <= 0xf4) {
            len = 4, cp = c & 0x07, min = 0x10000;
        } else {
            out += u'\ufffd';
            i++;
            continue;
        }
        int got = 1;
        while (got < len && i + got < n && ((unsigned char)utf8[i + got] & 0xc0) == 0x80) {
            cp = (cp << 6) | ((unsigned char)utf8[i + got] & 0x3f);
            got++;
        }
        if (got < len || cp < min || cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff)) {
            // The bytes read so far are the malformed sequence
            out += u'\ufffd';
            i += got;
            continue;
        }
        if (cp >= 0x10000) {
            cp -= 0x10000;
            out += char16_t(0xd800 + (cp >> 10));
            out += char16_t(0xdc00 + (cp & 0x3ff));
        } else {
            out += char16_t(cp);
        }
        i += len;
    }
    return out;
}

} // namespace xftl::kt
