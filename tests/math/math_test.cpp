// Checks src/engine/math's points: see run.sh. The expected values are what
// the parent's Kotlin gives.
#include <climits>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>

#include "engine/Kotlin.h"
#include "engine/math/ConstFPoint.h"
#include "engine/math/ConstPoint.h"
#include "engine/math/Direction.h"
#include "engine/math/MutFPoint.h"
#include "engine/math/Point.h"
#include "engine/math/Rectangle.h"
#include "engine/rendering/Image.h"

using namespace xftl::math;
namespace kt = xftl::kt;

namespace {

int failures = 0;

void check(bool ok, const char *what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        failures++;
    }
}

void checkPoint(const IPoint &got, int x, int y, const char *what) {
    if (got.x != x || got.y != y) {
        std::printf("FAIL: %s: got %d,%d, want %d,%d\n", what, got.x, got.y, x, y);
        failures++;
    }
}

void checkInt(int got, int want, const char *what) {
    if (got != want) {
        std::printf("FAIL: %s: got %d, want %d\n", what, got, want);
        failures++;
    }
}

template <typename F> void checkThrows(F f, const char *what) {
    try {
        f();
        std::printf("FAIL: %s: didn't throw\n", what);
        failures++;
    } catch (const std::exception &) {
    }
}

// Kotlin's conversions
void kotlinHelpers() {
    checkInt(kt::toInt(2.9), 2, "toInt 2.9");
    checkInt(kt::toInt(-2.9), -2, "toInt -2.9 (toward zero)");
    checkInt(kt::toInt(NAN), 0, "toInt NaN");
    checkInt(kt::toInt(1e20), INT_MAX, "toInt saturates up");
    checkInt(kt::toInt(-1e20), INT_MIN, "toInt saturates down");
    checkInt(kt::roundToInt(2.5), 3, "roundToInt 2.5");
    checkInt(kt::roundToInt(-2.5), -2, "roundToInt -2.5 (half up)");
    checkInt(kt::roundToInt(-2.6), -3, "roundToInt -2.6");
    checkThrows([] { kt::roundToInt(NAN); }, "roundToInt NaN");
    checkInt(kt::divide(-7, 2), -3, "-7 / 2");
    checkInt(kt::divide(INT_MIN, -1), INT_MIN, "MIN / -1 wraps");
    checkThrows([] { kt::divide(1, 0); }, "1 / 0");
    checkInt(kt::floorDiv(-7, 2), -4, "floorDiv -7, 2");
    checkInt(kt::floorDiv(7, -2), -4, "floorDiv 7, -2");
    checkInt(kt::floorDiv(-8, 2), -4, "floorDiv -8, 2");
    checkInt(kt::floorDiv(7, 2), 3, "floorDiv 7, 2");
    checkInt(kt::floorDiv(INT_MIN, -1), INT_MIN, "floorDiv MIN, -1");

    check(kt::min(1.0f, 2.0f) == 1.0f && std::isnan(kt::min(NAN, 1.0f)) && std::isnan(kt::min(1.0f, NAN)),
          "min, NaN wins");
    check(std::signbit(kt::min(0.0f, -0.0f)) && std::signbit(kt::min(-0.0f, 0.0f)), "min, -0 is less");

    check(kt::toIntOrNull("42") == 42 && kt::toIntOrNull("-42") == -42 && kt::toIntOrNull("+7") == 7, "toIntOrNull");
    check(kt::toIntOrNull("2147483647") == INT_MAX && kt::toIntOrNull("-2147483648") == INT_MIN, "toIntOrNull limits");
    check(!kt::toIntOrNull("2147483648") && !kt::toIntOrNull("-2147483649") && !kt::toIntOrNull("99999999999999999999"),
          "toIntOrNull out of range");
    check(!kt::toIntOrNull("") && !kt::toIntOrNull("-") && !kt::toIntOrNull(" 1") && !kt::toIntOrNull("1.0") &&
              !kt::toIntOrNull("0x10"),
          "toIntOrNull not a number");

    check(kt::utf16("aZ") == u"aZ", "utf16 ASCII");
    check(kt::utf16("\xc3\xa9\xe2\x82\xac") == u"\u00e9\u20ac", "utf16 2 and 3 bytes");
    check(kt::utf16("\xf0\x9f\x98\x80") == std::u16string{0xd83d, 0xde00}, "utf16 4 bytes: a surrogate pair");
    check(kt::utf16("\xff") == u"\ufffd", "utf16 bad byte");
    check(kt::utf16("\xc3") == u"\ufffd", "utf16 cut sequence");
    check(kt::utf16("\xe2\x82x") == u"\ufffdx", "utf16 cut in the middle");
    check(kt::utf16("\xc0\x80") == u"\ufffd\ufffd", "utf16 overlong");
    check(kt::utf16("\xed\xa0\x80") == u"\ufffd", "utf16 encoded surrogate");
}

void ipoint() {
    ConstPoint a(3, -4);
    Point b(1, 2);

    check(ConstPoint(0, 3).isVertical() && !ConstPoint(1, 3).isVertical(), "isVertical");
    check(ConstPoint(3, 0).isHorizontal() && !ConstPoint::ZERO.isHorizontal(), "isHorizontal");
    check(ConstPoint::ZERO.isZero() && !a.isZero(), "isZero");
    check(a.isDiagonal() && !ConstPoint(0, 1).isDiagonal(), "isDiagonal");
    check(ConstPoint(0, -2).isCardinal() && !ConstPoint::ZERO.isCardinal() && !a.isCardinal(), "isCardinal");

    checkPoint(a + b, 4, -2, "+");
    checkPoint(a - b, 2, -6, "-");
    checkPoint(-a, -3, 4, "unary -");
    checkPoint(a * b, 3, -8, "* point");
    checkPoint(a * 3, 9, -12, "* int");
    checkPoint(a.min(b), 1, -4, "min");
    checkPoint(a.abs(), 3, 4, "abs");
    checkPoint(b.constPoint(), 1, 2, "constPoint");

    check(a.posEq(ConstPoint(3, -4)) && a.posEq(3, -4) && !a.posEq(b), "posEq");
    checkInt(a.distToSq(b), 4 + 36, "distToSq");
    checkInt(a.distToSq(0, 0), 25, "distToSq x, y");
    checkInt(a.distTo(0, 0), 5, "distTo");
    checkInt(a.distTo(b), 6, "distTo rounds (6.32)");
    checkInt(ConstPoint(0, 0).distTo(1, 1), 1, "distTo 1.41");
    checkInt(ConstPoint(0, 0).distTo(3, 4), 5, "distTo exact");
    checkInt(ConstPoint(0, 0).distTo(1, 2), 2, "distTo 2.24");

    checkPoint(ConstPoint(7, -7).divideTruncate(2.0f), 3, -3, "divideTruncate float");
    checkPoint(ConstPoint(7, -7).divideTruncate(ConstPoint(2, 2)), 3, -3, "divideTruncate point");
    checkThrows([] { ConstPoint(1, 1).divideTruncate(ConstPoint(0, 1)); }, "divideTruncate by zero");
    checkPoint(ConstPoint(7, -7).divideTruncate(0.0f), INT_MAX, INT_MIN, "divideTruncate by 0f saturates");

    ConstPoint pos(10, 20), size(5, 5);
    check(ConstPoint(10, 20).containedInBox(pos, size), "containedInBox corner");
    check(ConstPoint(14, 24).containedInBox(pos, size), "containedInBox far corner");
    check(!ConstPoint(15, 24).containedInBox(pos, size), "containedInBox right edge out");
    check(!ConstPoint(9, 22).containedInBox(pos, size), "containedInBox left out");
}

void equality() {
    ConstPoint c(1, 2);
    Point p(1, 2);
    check(c == p && p == c && c == ConstPoint(1, 2) && p == Point(1, 2), "ConstPoint and Point equal by place");
    check(c != ConstPoint(2, 1), "different places");
    checkInt(c.hashCode(), 33, "ConstPoint hashCode");
    checkInt(p.hashCode(), 33, "Point hashCode");
    checkInt(ConstPoint(INT_MAX, 1).hashCode(), int(31u * unsigned(INT_MAX) + 1u), "hashCode wraps");
    check(c.toString() == "ConstPoint(x=1, y=2)", "ConstPoint toString");
    check(p.toString() == "Point(x=1, y=2)", "Point toString");

    // Kotlin: ConstPoint.equals takes any IPoint, Direction's is identity
    check(ConstPoint(0, -1) == Direction::UP, "ConstPoint == Direction at its place");
    check(Direction::UP != ConstPoint(0, -1), "Direction != ConstPoint");
    check(Direction::UP == Direction::UP && Direction::UP != Direction::DOWN, "Direction ==");

    // Room.kt's HashSet<ConstPoint>, PathFinder.kt's HashMap<ConstPoint, Node>
    std::unordered_set<ConstPoint> set;
    set.insert(ConstPoint(1, 2));
    set.insert(ConstPoint(p));
    set.insert(ConstPoint(2, 1));
    checkInt(int(set.size()), 2, "HashSet<ConstPoint>");
    std::unordered_map<ConstPoint, int> map;
    map[ConstPoint(4, 5)] = 1;
    map[ConstPoint(4, 5)]++;
    checkInt(map[ConstPoint(4, 5)], 2, "HashMap<ConstPoint, ...>");
}

void point() {
    Point p(5, 6);
    p += ConstPoint(1, 1);
    checkPoint(p, 6, 7, "+=");
    p -= ConstPoint(2, 3);
    checkPoint(p, 4, 4, "-=");
    p.add(1, -1);
    checkPoint(p, 5, 3, "add");
    p.sub(1, 1);
    checkPoint(p, 4, 2, "sub");
    p.mult(3);
    checkPoint(p, 12, 6, "mult");
    p *= -1;
    checkPoint(p, -12, -6, "*=");
    p.divide(5);
    checkPoint(p, -2, -1, "divide truncates");
    p.set(-7, 7);
    p.divideFloor(2);
    checkPoint(p, -4, 3, "divideFloor");
    checkThrows([&p] { p.divide(0); }, "divide by zero");
    p.set(Direction::LEFT);
    checkPoint(p, -1, 0, "set IPoint");
    p.set(8, 9);
    checkPoint(p, 8, 9, "set x, y");
    p.x += 2;
    p.y -= 4;
    checkPoint(p, 10, 5, "x += and y -=");

    Point copy(p);
    copy.x = 0;
    checkPoint(p, 10, 5, "a copy is another point (Kotlin's copy())");
}

void fpoints() {
    ConstFPoint a(2.75f, -3.5f);
    checkPoint(a, 2, -3, "FPoint's x, y toward zero");
    check(a.xf() == 2.75f && a.yf() == -3.5f, "xf, yf");
    check(ConstFPoint(3, 4).fLengthSq() == 25.0f && ConstFPoint(3, 4).fLength() == 5.0f, "fLength");

    ConstFPoint sum = a + ConstFPoint(0.5f, 0.5f);
    check(sum.xf() == 3.25f && sum.yf() == -3.0f, "FPoint + FPoint is a ConstFPoint");
    checkPoint(sum, 3, -3, "its x, y");
    ConstFPoint diff = a - MutFPoint(1.0f, 1.0f);
    check(diff.xf() == 1.75f && diff.yf() == -4.5f, "FPoint - FPoint");
    // An FPoint plus a point that isn't one: IPoint's +, in Ints
    ConstPoint intSum = a + ConstPoint(1, 1);
    checkPoint(intSum, 3, -2, "FPoint + IPoint is a ConstPoint");

    check(a.dot(ConstPoint(2, 2)) == 2.75f * 2 + -3.5f * 2, "dot IPoint");
    check(a.dot(ConstFPoint(0.5f, 2.0f)) == 2.75f * 0.5f + -3.5f * 2.0f, "dot FPoint");

    ConstFPoint fromInt = ConstPoint(7, -8).fConst();
    check(fromInt.xf() == 7.0f && fromInt.yf() == -8.0f, "fConst");
    check(ConstFPoint::ZERO.xf() == 0.0f && ConstFPoint::ZERO.isZero(), "ConstFPoint::ZERO");

    MutFPoint m(0.0f, 0.0f);
    m.setXf(1.5f);
    m.setYf(-0.5f);
    checkPoint(m, 1, 0, "setXf, setYf keep x, y");
    m.setXf(m.xf() + 2.0f);
    checkPoint(m, 3, 0, "xf += (Kotlin's position.xf += ...)");
    m *= 2.0f;
    check(m.xf() == 7.0f && m.yf() == -1.0f, "*= float");
    checkPoint(m, 7, -1, "*= keeps x, y");
    m.set(ConstPoint(4, 5));
    checkPoint(m, 4, 5, "set IPoint");
    m.set(a);
    check(m.xf() == 2.75f && m.yf() == -3.5f, "set FPoint");
    m.set(-0.9f, 0.9f);
    checkPoint(m, 0, 0, "set floats");

    // Identity equality, as Kotlin's (the FPoints don't override equals)
    ConstFPoint b(2.75f, -3.5f);
    check(a == a && a != b, "FPoint == is identity");
    check(ConstPoint(2, -3) == a, "ConstPoint == an FPoint at its place");
    check(a.toString() == "ConstFPoint(xf=2.750000, yf=-3.500000)", "ConstFPoint toString");

    // An FPoint passed as an IPoint (AbstractProjectile's position)
    checkInt(ConstPoint(0, 0).distToSq(a), 4 + 9, "FPoint as IPoint");

    // Kotlin's var position: ConstFPoint gets a new one
    ConstFPoint var = ConstFPoint::ZERO;
    var = ConstFPoint(9.5f, 1.0f);
    checkPoint(var, 9, 1, "ConstFPoint assignment");
}

void direction() {
    const char *names[] = {"UP", "UP_RIGHT", "RIGHT", "RIGHT_DOWN", "DOWN", "DOWN_LEFT", "LEFT", "LEFT_UP"};
    int xs[] = {0, 1, 1, 1, 0, -1, -1, -1};
    int ys[] = {-1, -1, 0, 1, 1, 1, 0, -1};
    for (int i = 0; i < 8; i++) {
        const Direction &d = *Direction::values()[i];
        checkPoint(d, xs[i], ys[i], names[i]);
        checkInt(d.angle, i * 45, "angle");
        checkInt(d.ordinal, i, "ordinal");
        check(d.toString() == names[i], "name");
        check(&d.opposite().opposite() == &d, "opposite twice");
        checkPoint(d.opposite(), -xs[i], -ys[i], "opposite");
    }
    check(&Direction::UP.opposite() == &Direction::DOWN, "UP's opposite");
    check(&Direction::RIGHT_DOWN.opposite() == &Direction::LEFT_UP, "RIGHT_DOWN's opposite");

    check(Direction::CARDINALS[0] == &Direction::UP && Direction::CARDINALS[3] == &Direction::RIGHT, "CARDINALS");
    for (const Direction *d : Direction::CARDINALS)
        check(d->isCardinal(), "CARDINALS are cardinal");
    for (const Direction *d : Direction::DIAGONALS)
        check(d->isDiagonal(), "DIAGONALS are diagonal");

    check(Direction::fromPoint(Direction::LEFT) == &Direction::LEFT, "fromPoint Direction");
    check(Direction::fromPoint(ConstPoint(1, 1)) == &Direction::RIGHT_DOWN, "fromPoint ConstPoint");
    check(Direction::fromPoint(Point(-1, -1)) == &Direction::LEFT_UP, "fromPoint Point");
    check(Direction::fromPoint(ConstPoint(2, 0)) == nullptr, "fromPoint none");
    check(Direction::fromPoint(ConstPoint::ZERO) == nullptr, "fromPoint zero");

    struct {
        int angle;
        const Direction *want;
    } angles[] = {
        {0, &Direction::UP},          {22, &Direction::UP},         {23, &Direction::UP_RIGHT},
        {44, &Direction::UP_RIGHT},   {90, &Direction::RIGHT},      {337, &Direction::LEFT_UP},
        {338, &Direction::UP},        {315, &Direction::LEFT_UP},   {-1, &Direction::UP},
        {-22, &Direction::UP},        {-24, &Direction::LEFT_UP},   {-90, &Direction::LEFT},
        {720 + 180, &Direction::DOWN}, {-720 - 90, &Direction::LEFT}, {INT_MAX, &Direction::DOWN_LEFT},
    };
    for (auto &a : angles) {
        if (&Direction::fromAngle(a.angle) != a.want) {
            std::printf("FAIL: fromAngle(%d) is %s, want %s\n", a.angle, Direction::fromAngle(a.angle).name,
                        a.want->name);
            failures++;
        }
    }

    // Not UP, whatever its comment says: -0f makes atan2 give pi, in Kotlin too
    check(&Direction::bestFit(0.0f, 0.0f) == &Direction::DOWN, "bestFit 0,0 is DOWN");
    check(&Direction::bestFit(ConstPoint(3, 3), ConstPoint(3, 3)) == &Direction::DOWN, "bestFit same point");
    check(&Direction::bestFit(0.0f, -5.0f) == &Direction::UP, "bestFit up");
    check(&Direction::bestFit(5.0f, 0.0f) == &Direction::RIGHT, "bestFit right");
    check(&Direction::bestFit(0.0f, 5.0f) == &Direction::DOWN, "bestFit down");
    check(&Direction::bestFit(-5.0f, 0.0f) == &Direction::LEFT, "bestFit left");
    check(&Direction::bestFit(3.0f, 3.0f) == &Direction::RIGHT_DOWN, "bestFit right down");
    check(&Direction::bestFit(-3.0f, -3.1f) == &Direction::LEFT_UP, "bestFit left up");
    check(&Direction::bestFit(1.0f, -10.0f) == &Direction::UP, "bestFit nearly up");
    check(&Direction::bestFit(ConstPoint(10, 10), ConstPoint(0, 10)) == &Direction::LEFT, "bestFit from, to");
    check(&Direction::bestFit(ConstPoint(10, 10), Point(12, 8)) == &Direction::UP_RIGHT, "bestFit from, to diag");
}

void rectangle() {
    Point pos(10, 20);
    Rectangle r(pos, ConstPoint(7, 4));
    pos.x = 0;
    checkPoint(r.pos(), 10, 20, "Rectangle keeps a copy");
    checkPoint(r.size(), 7, 4, "size");
    checkPoint(r.centre(), 13, 22, "centre truncates");
}

void image() {
    xftl::rendering::Image img(0, 0, 32, 16, nullptr);
    checkPoint(img.imageSize(), 32, 16, "Image::imageSize");
}

} // namespace

int main() {
    kotlinHelpers();
    ipoint();
    equality();
    point();
    fpoints();
    direction();
    rectangle();
    image();
    return failures == 0 ? 0 : 1;
}
