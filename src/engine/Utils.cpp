// Port of part of app/src/main/java/xyz/znix/xftl/Utils.kt: see Utils.h.
#include "engine/Utils.h"

#include <stdexcept>

#include "engine/JDOM.h"
#include "engine/Kotlin.h"

namespace xftl {

std::string requireAttributeValue(const pugi::xml_node &element, const std::string &name) {
    pugi::xml_attribute attribute = element.attribute(name.c_str());
    if (!attribute)
        throw std::runtime_error("Missing mandatory attribute " + name + " on element " + element.name());
    return attribute.value();
}

int requireAttributeValueInt(const pugi::xml_node &element, const std::string &name) {
    std::optional<int> value = kt::toIntOrNull(requireAttributeValue(element, name));
    if (!value)
        throw std::runtime_error("Could not parse attribute " + name + " as int on " + element.name());
    return *value;
}

std::string replaceArg(const std::string &s, const std::string &value, int index) {
    std::string from = "\\" + std::to_string(index);
    std::string out = s;
    for (size_t at = 0; (at = out.find(from, at)) != std::string::npos; at += value.size())
        out.replace(at, from.size(), value);
    return out;
}

std::string replaceArg(const std::string &s, int value, int index) {
    return replaceArg(s, std::to_string(value), index);
}

math::ConstPoint Utils::parsePosElem(const pugi::xml_node &elem) {
    jdom::require(elem, "for a position");
    int x = kt::parseInt(jdom::require(jdom::getAttributeValue(elem, "x"), "attribute x"));
    int y = kt::parseInt(jdom::require(jdom::getAttributeValue(elem, "y"), "attribute y"));
    return math::ConstPoint(x, y);
}

} // namespace xftl
