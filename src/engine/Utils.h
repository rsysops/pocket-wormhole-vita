// Port of part of app/src/main/java/xyz/znix/xftl/Utils.kt, ported up to
// the parent's commit in UPSTREAM_PORTED: requireAttributeValue,
// requireAttributeValueInt and Utils.parsePosElem, on pugixml's nodes
// (JDOM's Element), and String.replaceArg for an Int or a String.
//
// Not ported yet: the rest (the constants, VisualRandom, the lerps,
// replaceArg for a Float, which needs UIUtils, Utils.drawStenciled...).
#pragma once

#include <string>

#include "engine/math/ConstPoint.h"
#include "pugixml.hpp"

namespace xftl {

// Throw std::runtime_error (Kotlin's error()) when the attribute is missing
std::string requireAttributeValue(const pugi::xml_node &element, const std::string &name);

// Throw std::runtime_error when the attribute is missing, or isn't an Int
int requireAttributeValueInt(const pugi::xml_node &element, const std::string &name);

// String.replaceArg(value, index): every "\<index>" in [s] becomes [value]
std::string replaceArg(const std::string &s, const std::string &value, int index = 1);
std::string replaceArg(const std::string &s, int value, int index = 1);

class Utils {
public:
    /**
     * Given an element with the attributes 'x' and 'y', return a ConstPoint matching them.
     */
    // Throws std::runtime_error for a missing attribute (or a null element),
    // std::invalid_argument if it isn't an Int
    static math::ConstPoint parsePosElem(const pugi::xml_node &elem);
};

} // namespace xftl
