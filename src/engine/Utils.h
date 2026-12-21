// Port of part of app/src/main/java/xyz/znix/xftl/Utils.kt, ported up to
// the parent's commit in UPSTREAM_PORTED: requireAttributeValue and
// requireAttributeValueInt, on pugixml's nodes (JDOM's Element).
//
// Not ported yet: the rest (the constants, VisualRandom, the lerps,
// drawStenciled...).
#pragma once

#include <string>

#include "pugixml.hpp"

namespace xftl {

// Throw std::runtime_error (Kotlin's error()) when the attribute is missing
std::string requireAttributeValue(const pugi::xml_node &element, const std::string &name);

// Throw std::runtime_error when the attribute is missing, or isn't an Int
int requireAttributeValueInt(const pugi::xml_node &element, const std::string &name);

} // namespace xftl
