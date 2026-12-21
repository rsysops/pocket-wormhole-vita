// Port of app/src/main/java/xyz/znix/xftl/rendering/Colour.kt (Colour),
// ported up to the parent's commit in UPSTREAM_PORTED.
#pragma once

namespace xftl::rendering {

// This is largely copied from Slick's colour class, under the BSD licence.
//
// A value in C++: copied where Kotlin shares the object, and compared by
// value. The named colours (white...) are constants.
class Colour {
public:
    float r, g, b, a;

    Colour(float r, float g, float b, float a = 1) : r(r), g(g), b(b), a(a) {}

    Colour(int red, int green, int blue, int alpha = 255)
        : Colour(red / 255.0f, green / 255.0f, blue / 255.0f, alpha / 255.0f) {}

    bool operator==(const Colour &o) const { return r == o.r && g == o.g && b == o.b && a == o.a; }
    bool operator!=(const Colour &o) const { return !(*this == o); }

    static Colour lerp(const Colour &colour1, const Colour &colour2, float fraction);

    static const Colour transparent;
    static const Colour white;
    static const Colour yellow;
    static const Colour red;
    static const Colour blue;
    static const Colour green;
    static const Colour black;
    static const Colour gray;
    static const Colour cyan;
    static const Colour darkGray;
    static const Colour lightGray;
    static const Colour pink;
    static const Colour orange;
    static const Colour magenta;
};

} // namespace xftl::rendering
