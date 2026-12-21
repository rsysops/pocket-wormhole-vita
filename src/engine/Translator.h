// Port of app/src/main/java/xyz/znix/xftl/Translator.kt (Translator,
// GameText, Element.getGameTextChild), ported up to the parent's commit in
// UPSTREAM_PORTED.
#pragma once

#include <optional>
#include <string>
#include <unordered_map>

#include "pugixml.hpp"

namespace xftl {

class Datafile;
class GameText;

class Translator {
public:
    // Throws std::invalid_argument if one of the language's files isn't in
    // the datafile, DatafileException if it can't be parsed, and
    // std::runtime_error if the embedded strings are missing or broken
    Translator(Datafile &df, const std::string &lang);

    /**
     * Used for the select-a-datafile screen, as we don't have a main
     * datafile to use at that point.
     */
    explicit Translator(const std::string &embeddedPath);

    const std::unordered_map<std::string, std::string> &translations() const { return translations_; }

    std::string operator[](const std::string &key) const;

    /**
     * Convenience helper for [GameText.get].
     */
    std::string operator[](const GameText &text) const;

private:
    void parseFile(const std::string &filename, Datafile &df);
    void parseEmbedded(const std::string &path);
    void parseDoc(const std::string &fileName, const pugi::xml_document &doc);

    std::unordered_map<std::string, std::string> translations_;
};

/**
 * Represents a string parsed from the XML files that may or may not be localised.
 */
class GameText {
public:
    std::string get(const Translator &translator) const;

    // These are for use in automated tests only!
    const std::optional<std::string> &getLiteralForTesting() const { return literal_; }
    const std::optional<std::string> &getKeyForTesting() const { return key_; }

    static GameText parse(const pugi::xml_node &elem);
    static GameText localised(const std::string &key) { return GameText(std::nullopt, key); }
    static GameText literal(const std::string &string) { return GameText(string, std::nullopt); }

private:
    GameText(std::optional<std::string> literal, std::optional<std::string> key)
        : literal_(std::move(literal)), key_(std::move(key)) {}

    std::optional<std::string> literal_;
    std::optional<std::string> key_;
};

// Element.getGameTextChild(name): nullopt without such a child
std::optional<GameText> getGameTextChild(const pugi::xml_node &element, const char *name);

} // namespace xftl
