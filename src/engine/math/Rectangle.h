// Port of app/src/main/java/xyz/znix/xftl/math/Rectangle.kt (Rectangle),
// ported up to the parent's commit in UPSTREAM_PORTED. See IPoint.h.
#pragma once

#include "engine/math/ConstPoint.h"

namespace xftl::math {

class Rectangle {
public:
    Rectangle(const IPoint &pos, const IPoint &size) : m_pos(pos), m_size(size) {}

    const ConstPoint &pos() const { return m_pos; }
    const ConstPoint &size() const { return m_size; }

    ConstPoint centre() const { return m_pos + m_size.divideTruncate(2.0f); }

private:
    ConstPoint m_pos;
    ConstPoint m_size;
};

} // namespace xftl::math
