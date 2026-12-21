// Port of app/src/main/java/xyz/znix/xftl/math/Matrix3f.kt (Matrix3f),
// ported up to the parent's commit in UPSTREAM_PORTED.
#pragma once

namespace xftl::math {

/**
 * A 3x3 float matrix, useful for 2D affine transforms.
 *
 * Similarly to how 3D can use 4x4 matrices, this size lets us transform points
 * about the origin, and the 3rd column lets us translate points by representing
 * them as x,y,w (w=1) vectors.
 *
 * Copied with the copy constructor, where Kotlin calls Matrix3f(other).
 */
class Matrix3f {
public:
    // The members, named with a m<row><column> naming scheme.
    // This is effectively m<y><x> if you used x,y indices into the matrix.

    float m00 = 1;
    float m10 = 0;
    float m20 = 0;

    float m01 = 0;
    float m11 = 1;
    float m21 = 0;

    float m02 = 0;
    float m12 = 0;
    float m22 = 1;
};

} // namespace xftl::math
