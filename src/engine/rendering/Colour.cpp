#include "engine/rendering/Colour.h"

namespace xftl::rendering {

Colour Colour::lerp(const Colour &colour1, const Colour &colour2, float fraction) {
    return Colour(colour1.r * (1 - fraction) + colour2.r * fraction, colour1.g * (1 - fraction) + colour2.g * fraction,
                  colour1.b * (1 - fraction) + colour2.b * fraction, colour1.a * (1 - fraction) + colour2.a * fraction);
}

const Colour Colour::transparent(0.0f, 0.0f, 0.0f, 0.0f);
const Colour Colour::white(1.0f, 1.0f, 1.0f, 1.0f);
const Colour Colour::yellow(1.0f, 1.0f, 0.0f, 1.0f);
const Colour Colour::red(1.0f, 0.0f, 0.0f, 1.0f);
const Colour Colour::blue(0.0f, 0.0f, 1.0f, 1.0f);
const Colour Colour::green(0.0f, 1.0f, 0.0f, 1.0f);
const Colour Colour::black(0.0f, 0.0f, 0.0f, 1.0f);
const Colour Colour::gray(0.5f, 0.5f, 0.5f, 1.0f);
const Colour Colour::cyan(0.0f, 1.0f, 1.0f, 1.0f);
const Colour Colour::darkGray(0.3f, 0.3f, 0.3f, 1.0f);
const Colour Colour::lightGray(0.7f, 0.7f, 0.7f, 1.0f);
const Colour Colour::pink(255, 175, 175, 255);
const Colour Colour::orange(255, 200, 0, 255);
const Colour Colour::magenta(255, 0, 255, 255);

} // namespace xftl::rendering
