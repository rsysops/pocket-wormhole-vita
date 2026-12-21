// Port of part of app/src/main/java/xyz/znix/xftl/Utils.kt: see Utils.h.
#include "engine/Utils.h"

#include <stdexcept>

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

} // namespace xftl
