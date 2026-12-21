// Port of app/src/main/java/xyz/znix/xftl/FontOverrideData.kt
// (FontOverrideData), ported up to the parent's commit in UPSTREAM_PORTED.
#include "engine/FontOverrideData.h"

#include <cstdio>
#include <stdexcept>

#include "engine/Utils.h"
#include "engine/sys/XftlResources.h"
#include "pugixml.hpp"

namespace xftl {

const std::unordered_map<std::string, FontOverrideData::FontInfo> &FontOverrideData::fonts() {
    return loadedFonts();
}

std::unordered_map<std::string, FontOverrideData::FontInfo> &FontOverrideData::loadedFonts() {
    static std::unordered_map<std::string, FontInfo> fonts = load();
    return fonts;
}

void FontOverrideData::debugReload() {
    std::unordered_map<std::string, FontInfo> newData;
    try {
        newData = load();
    } catch (const std::exception &ex) {
        std::fprintf(stderr, "Failed to load new font data! %s\n", ex.what());
        return;
    }

    std::unordered_map<std::string, FontInfo> &map = loadedFonts();
    map.clear();
    for (auto &entry : newData)
        map.emplace(entry.first, entry.second);
}

std::unordered_map<std::string, FontOverrideData::FontInfo> FontOverrideData::load() {
    std::unordered_map<std::string, FontInfo> newFonts;

    // Kotlin's SafeXML builder, with entities not expanded: pugixml never
    // reads a DTD's entities
    const std::string path = "assets/font-data-override.xml";
    std::optional<std::vector<uint8_t>> bytes = sys::XftlResources::open(path);
    if (!bytes)
        throw std::runtime_error("Missing resource " + path);
    pugi::xml_document doc;
    pugi::xml_parse_result result = doc.load_buffer(bytes->data(), bytes->size());
    if (!result)
        throw std::runtime_error(path + ": " + result.description() + " at offset " + std::to_string(result.offset));

    pugi::xml_node root = doc.document_element();
    if (std::string(root.name()) != "fontdata")
        throw std::invalid_argument("Failed requirement.");

    for (pugi::xml_node elem : root.children("font")) {
        std::string name = requireAttributeValue(elem, "name");
        std::optional<int> lineTop;
        if (pugi::xml_node child = elem.child("lineTop"))
            lineTop = requireAttributeValueInt(child, "value");
        std::optional<int> baselineOffset;
        if (pugi::xml_node child = elem.child("lineBottom"))
            baselineOffset = requireAttributeValueInt(child, "value");
        newFonts.insert_or_assign(name, FontInfo(lineTop, baselineOffset));
    }

    return newFonts;
}

} // namespace xftl
