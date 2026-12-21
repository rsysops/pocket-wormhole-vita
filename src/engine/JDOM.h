// JDOM's Element methods that the parent uses, on pugixml's nodes (the
// port's XML, docs/PORTING.md). Not a port of a parent file.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "engine/Kotlin.h"
#include "pugixml.hpp"

namespace xftl::jdom {

// getChildren(): the child elements (not the text or comments between them)
inline std::vector<pugi::xml_node> getChildren(const pugi::xml_node &element) {
    std::vector<pugi::xml_node> children;
    for (pugi::xml_node child : element.children()) {
        if (child.type() == pugi::node_element)
            children.push_back(child);
    }
    return children;
}

// getChildren(name)
inline std::vector<pugi::xml_node> getChildren(const pugi::xml_node &element, const char *name) {
    std::vector<pugi::xml_node> children;
    for (pugi::xml_node child : element.children(name))
        children.push_back(child);
    return children;
}

// getChild(name): the first child element of that name; a null node (false)
// for none, where JDOM gives null
inline pugi::xml_node getChild(const pugi::xml_node &element, const char *name) { return element.child(name); }

// getText(): the element's own text and CDATA, not its children's
inline std::string getText(const pugi::xml_node &element) {
    std::string text;
    for (pugi::xml_node child : element.children()) {
        if (child.type() == pugi::node_pcdata || child.type() == pugi::node_cdata)
            text += child.value();
    }
    return text;
}

// getTextTrim(): getText(), trimmed as Java's String.trim()
inline std::string getTextTrim(const pugi::xml_node &element) { return kt::trim(getText(element)); }

// getChildTextTrim(name): nullopt without such a child
inline std::optional<std::string> getChildTextTrim(const pugi::xml_node &element, const char *name) {
    pugi::xml_node child = element.child(name);
    if (!child)
        return std::nullopt;
    return getTextTrim(child);
}

// getAttributeValue(name): nullopt without it
inline std::optional<std::string> getAttributeValue(const pugi::xml_node &element, const char *name) {
    pugi::xml_attribute attribute = element.attribute(name);
    if (!attribute)
        return std::nullopt;
    return std::string(attribute.value());
}

// Kotlin's !! (and a platform type used as non-null) on what JDOM gave:
// throws std::runtime_error (Kotlin's NullPointerException)
inline pugi::xml_node require(const pugi::xml_node &node, const char *what) {
    if (!node)
        throw std::runtime_error(std::string("Missing element ") + what);
    return node;
}

inline std::string require(const std::optional<std::string> &value, const char *what) {
    if (!value)
        throw std::runtime_error(std::string("Missing ") + what);
    return *value;
}

} // namespace xftl::jdom
