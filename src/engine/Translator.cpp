// Port of app/src/main/java/xyz/znix/xftl/Translator.kt, ported up to the
// parent's commit in UPSTREAM_PORTED.
#include "engine/Translator.h"

#include <cstdio>
#include <stdexcept>

#include "engine/Datafile.h"
#include "engine/JDOM.h"
#include "engine/sys/XftlResources.h"

namespace xftl {

namespace {

// Kotlin's String.replace(old, new): every occurrence
std::string replaceAll(std::string s, const std::string &from, const std::string &to) {
    size_t at = 0;
    while ((at = s.find(from, at)) != std::string::npos) {
        s.replace(at, from.size(), to);
        at += to.size();
    }
    return s;
}

} // namespace

Translator::Translator(Datafile &df, const std::string &lang) {
    auto load = [&](const std::string &name) { parseFile(name, df); };

    if (lang == "en") {
        load("data/text_achievements.xml");
        load("data/text_blueprints.xml");
        load("data/text_events.xml");
        load("data/text_misc.xml");
        load("data/text_sectorname.xml");
        load("data/text_tooltips.xml");
        load("data/text_tutorial.xml");
    } else if (lang == "zh") {
        load("data/text-zh-Hans.xml");
    } else {
        load("data/text-" + lang + ".xml");
    }

    // Put a when block here if/when our strings are translated.
    parseEmbedded("assets/lang/en.xml");
}

Translator::Translator(const std::string &embeddedPath) { parseEmbedded(embeddedPath); }

void Translator::parseFile(const std::string &filename, Datafile &df) {
    pugi::xml_document doc = df.parseXML(df[filename]);
    parseDoc(filename, doc);
}

void Translator::parseEmbedded(const std::string &path) {
    // Kotlin's SafeXML builder, with entities not expanded: pugixml never
    // reads a DTD's entities
    std::optional<std::vector<uint8_t>> bytes = sys::XftlResources::open(path);
    if (!bytes)
        throw std::runtime_error("Missing resource " + path);
    pugi::xml_document doc;
    pugi::xml_parse_result result = doc.load_buffer(bytes->data(), bytes->size());
    if (!result)
        throw std::runtime_error(path + ": " + result.description() + " at offset " + std::to_string(result.offset));

    parseDoc(path, doc);
}

void Translator::parseDoc(const std::string &fileName, const pugi::xml_document &doc) {
    for (pugi::xml_node elem : jdom::getChildren(doc.document_element())) {
        if (std::string(elem.name()) != "text") {
            std::printf("[WARN] Found invalid element '%s' in translation file '%s'\n", elem.name(), fileName.c_str());
            continue;
        }

        // (Kotlin keeps a text without a name under the key null, which
        // no lookup can reach: it's left out here)
        std::optional<std::string> name = jdom::getAttributeValue(elem, "name");
        if (!name)
            continue;
        translations_[*name] = replaceAll(jdom::getTextTrim(elem), "\\n", "\n");
    }
}

std::string Translator::operator[](const std::string &key) const {
    // Make it really obvious if a translation is missing
    auto it = translations_.find(key);
    return it != translations_.end() ? it->second : "could not find: " + key;
}

std::string Translator::operator[](const GameText &text) const { return text.get(*this); }

std::string GameText::get(const Translator &translator) const {
    if (literal_)
        return *literal_;

    return translator[*key_];
}

GameText GameText::parse(const pugi::xml_node &elem) {
    std::optional<std::string> id = jdom::getAttributeValue(elem, "id");
    if (id)
        return GameText(std::nullopt, id);

    return GameText(jdom::getTextTrim(elem), std::nullopt);
}

std::optional<GameText> getGameTextChild(const pugi::xml_node &element, const char *name) {
    pugi::xml_node elem = jdom::getChild(element, name);
    if (!elem)
        return std::nullopt;
    return GameText::parse(elem);
}

} // namespace xftl
