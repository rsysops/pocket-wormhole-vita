// Checks the engine's game data: see run.sh. The expected values follow the
// parent's Kotlin.
#include "engine/AnimationSpec.h"
#include "engine/Animations.h"
#include "engine/Datafile.h"
#include "engine/Kotlin.h"
#include "engine/Translator.h"
#include "engine/Utils.h"
#include "engine/sys/XftlResources.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

using namespace xftl;

namespace {

int failures = 0;

void check(bool ok, const std::string &what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what.c_str());
        failures++;
    }
}

void checkInt(long long got, long long want, const std::string &what) {
    if (got != want) {
        std::printf("FAIL: %s: got %lld, want %lld\n", what.c_str(), got, want);
        failures++;
    }
}

void checkStr(const std::string &got, const std::string &want, const std::string &what) {
    if (got != want) {
        std::printf("FAIL: %s: got \"%s\", want \"%s\"\n", what.c_str(), got.c_str(), want.c_str());
        failures++;
    }
}

template <typename E> void checkThrows(const std::function<void()> &f, const std::string &what) {
    try {
        f();
        std::printf("FAIL: %s: didn't throw\n", what.c_str());
        failures++;
    } catch (const E &) {
    } catch (const std::exception &e) {
        std::printf("FAIL: %s: threw something else: %s\n", what.c_str(), e.what());
        failures++;
    }
}

// A datafile of files given here, by name
class MapDatafile : public IVanillaDatafile {
public:
    explicit MapDatafile(const std::map<std::string, std::string> &files) {
        for (auto &file : files) {
            entries_.push_back({file.first, 0, uint32_t(file.second.size())});
            data_[file.first] = std::vector<uint8_t>(file.second.begin(), file.second.end());
        }
    }
    const std::vector<VanillaDatafileEntry> &getAllFiles() const override { return entries_; }
    bool containsFile(const std::string &name) const override { return data_.count(name) != 0; }
    std::vector<uint8_t> read(const VanillaDatafileEntry &file) override { return data_.at(file.name); }
    bool xmlCacheSupported() const override { return false; }

private:
    std::vector<VanillaDatafileEntry> entries_;
    std::map<std::string, std::vector<uint8_t>> data_;
};

pugi::xml_document xml(const std::string &text) {
    pugi::xml_document doc;
    pugi::xml_parse_result result = doc.load_string(text.c_str());
    if (!result)
        throw std::runtime_error(std::string("test XML: ") + result.description());
    return doc;
}

// ---- Kotlin's number parsing (Kotlin.h)

void parsing() {
    checkInt(kt::parseInt("-12"), -12, "parseInt");
    checkThrows<std::invalid_argument>([] { kt::parseInt(" 1"); }, "parseInt doesn't trim");
    check(kt::parseFloat("1.5") == 1.5f, "parseFloat");
    check(kt::parseFloat(" 2 ") == 2.0f, "parseFloat trims");
    check(kt::parseFloat("-.5f") == -0.5f, "parseFloat suffix f");
    check(kt::parseFloat("3D") == 3.0f, "parseFloat suffix D");
    check(kt::parseFloat("1e2") == 100.0f, "parseFloat exponent");
    check(kt::parseFloat("0x1.8p1") == 3.0f, "parseFloat hex");
    check(std::isnan(kt::parseFloat("NaN")), "parseFloat NaN");
    check(kt::parseFloat("-Infinity") == -INFINITY, "parseFloat -Infinity");
    for (const char *bad : {"", "f", ".", "inf", "nan", "1.5x", "0x10", "1,5", "--1", "1 2"})
        checkThrows<std::invalid_argument>([&] { kt::parseFloat(bad); }, std::string("parseFloat \"") + bad + "\"");

    pugi::xml_document doc = xml("<p x=\"3\" y=\"-4\"/>");
    math::ConstPoint p = Utils::parsePosElem(doc.document_element());
    check(p.x == 3 && p.y == -4, "parsePosElem");
    pugi::xml_document noY = xml("<p x=\"3\"/>");
    checkThrows<std::runtime_error>([&] { Utils::parsePosElem(noY.document_element()); }, "parsePosElem without y");
    checkThrows<std::runtime_error>([&] { Utils::parsePosElem(pugi::xml_node()); }, "parsePosElem on null");
}

// ---- The language files

const char *TEXT_MISC = R"(<?xml version="1.0" encoding="utf-8"?>
<FTL>
  <text name="continue">CONTINUE</text>
  <text name="multi">  Line one\nLine two  </text>
  <text name="override">from misc</text>
  <!-- a comment -->
  <notText name="x">ignored</notText>
  <text>no name</text>
</FTL>)";

std::string textFile(const std::string &name, const std::string &value) {
    return "<FTL><text name=\"" + name + "\">" + value + "</text></FTL>";
}

void translator() {
    std::map<std::string, std::string> files = {
        {"data/text_achievements.xml", textFile("ach", "Achievement")},
        {"data/text_blueprints.xml", textFile("bp", "Blueprint")},
        {"data/text_events.xml", textFile("ev", "Event")},
        {"data/text_misc.xml", TEXT_MISC},
        {"data/text_sectorname.xml", textFile("sec", "Sector")},
        {"data/text_tooltips.xml", textFile("override", "from tooltips")},
        {"data/text_tutorial.xml", textFile("tut", "Tutorial")},
        {"data/text-fr.xml", textFile("continue", "CONTINUER")},
        {"data/text-zh-Hans.xml", textFile("continue", "\xe7\xbb\xa7\xe7\xbb\xad")},
    };
    Datafile df(std::make_shared<MapDatafile>(files));

    Translator en(df, "en");
    checkStr(en["continue"], "CONTINUE", "en continue");
    checkStr(en["multi"], "Line one\nLine two", "trimmed, \\n made a newline");
    checkStr(en["override"], "from tooltips", "a later file wins");
    checkStr(en["ach"] + en["bp"] + en["ev"] + en["sec"] + en["tut"], "AchievementBlueprintEventSectorTutorial",
             "every English file");
    checkStr(en["x"], "could not find: x", "not a <text>: skipped");
    checkStr(en["nope"], "could not find: nope", "missing key");
    checkStr(en["xftl_edit_ship"], "EDIT SHIP", "the engine's own strings (assets/lang/en.xml)");
    check(en["xftl_select_datafile_desc"].find("Project Wormhole uses") == 0, "a multi-line embedded string");
    checkInt(long(en.translations().size()), 8 + 17, "the strings: 8 keys in the files, 17 embedded");

    checkStr(Translator(df, "fr")["continue"], "CONTINUER", "fr: text-fr.xml");
    checkStr(Translator(df, "zh")["continue"], "\xe7\xbb\xa7\xe7\xbb\xad", "zh: text-zh-Hans.xml");
    checkStr(Translator(df, "fr")["xftl_edit_ship"], "EDIT SHIP", "fr: the English embedded strings");
    checkThrows<std::invalid_argument>([&] { Translator(df, "de"); }, "a language without a file");

    Translator embedded("assets/lang/en.xml");
    checkStr(embedded["xftl_hotkeys_default_tooltip_none"], "Default: none", "embedded only");
    checkInt(long(embedded.translations().size()), 17, "embedded only: its 17 strings");
    checkThrows<std::runtime_error>([] { Translator("assets/lang/none.xml"); }, "a missing embedded file");

    // GameText: an id is a key, otherwise the text itself
    pugi::xml_document doc =
        xml("<bp><title id=\"continue\">ignored</title><short>  Literal  </short><desc id=\"nope\"/></bp>");
    pugi::xml_node bp = doc.document_element();
    std::optional<GameText> title = getGameTextChild(bp, "title");
    check(title && title->getKeyForTesting() == std::optional<std::string>("continue") &&
              !title->getLiteralForTesting(),
          "GameText from an id");
    checkStr(en[*title], "CONTINUE", "GameText translated");
    std::optional<GameText> shortText = getGameTextChild(bp, "short");
    check(shortText && shortText->getLiteralForTesting() == std::optional<std::string>("Literal"),
          "GameText literal, trimmed");
    checkStr(shortText->get(en), "Literal", "a literal isn't translated");
    checkStr(en[*getGameTextChild(bp, "desc")], "could not find: nope", "GameText with a missing key");
    check(!getGameTextChild(bp, "tip"), "no such child");
    checkStr(en[GameText::localised("bp")], "Blueprint", "GameText::localised");
    checkStr(en[GameText::literal("lit")], "lit", "GameText::literal");
}

// ---- The animations

const char *ANIMATIONS = R"(<FTL>
  <animSheet name="sheet" w="100" h="40" fw="20" fh="20">effects/sheet.png</animSheet>
  <animSheet name="explosion_big1" w="10" h="10" fw="5" fh="5">effects/broken.png</animSheet>
  <animSheet name="blank" w="0" h="0" fw="0" fh="0">effects/blank.png</animSheet>
  <anim name="walk">
    <sheet>sheet</sheet>
    <desc length="4" x="1" y="0"/>
    <time>2.0</time>
  </anim>
  <anim name="long">
    <sheet>sheet</sheet>
    <desc length="9" x="0" y="1"/>
    <time>1</time>
  </anim>
  <anim name="empty">
    <sheet>blank</sheet>
    <desc length="0" x="0" y="0"/>
  </anim>
  <anim name="unknownSheet"><sheet>nope</sheet><desc length="1" x="0" y="0"/><time>1</time></anim>
  <anim name="broken"><sheet>explosion_big1</sheet></anim>
  <weaponAnim name="gun">
    <sheet>sheet</sheet>
    <desc length="5" x="0" y="0"/>
    <chargedFrame>2</chargedFrame>
    <fireFrame>3</fireFrame>
    <firePoint x="10" y="5" charge="3"/>
    <mountPoint x="1" y="2"/>
    <chargeImage>weapons/glow.png</chargeImage>
    <boost>boostLater</boost>
  </weaponAnim>
  <weaponAnim name="plain">
    <sheet>sheet</sheet>
    <desc length="2" x="0" y="1"/>
    <chargedFrame>2</chargedFrame>
    <fireFrame>1</fireFrame>
    <firePoint x="0" y="0"/>
    <mountPoint x="0" y="0"/>
    <boost>missing</boost>
  </weaponAnim>
</FTL>)";

// A second file: the boost animation, defined after the weapon that names
// it, and a sheet replaced
const char *DLC_ANIMATIONS = R"(<FTL>
  <anim name="boostLater"><sheet>sheet</sheet><desc length="3" x="0" y="0"/><time>0.3</time></anim>
  <animSheet name="sheet" w="60" h="60" fw="30" fh="30">effects/sheet2.png</animSheet>
  <anim name="walk2"><sheet>sheet</sheet><desc length="2" x="0" y="0"/><time>1</time></anim>
  <anim name="explosion_big2"><sheet>sheet</sheet><desc length="1" x="0" y="0"/><time>1</time></anim>
  <anim name="explosion_big3"><sheet>sheet</sheet><desc length="1" x="0" y="0"/><time>1</time></anim>
  <anim name="explosion_big4"><sheet>sheet</sheet><desc length="1" x="0" y="0"/><time>1</time></anim>
</FTL>)";

void animations() {
    std::vector<pugi::xml_document> docs;
    docs.push_back(xml(ANIMATIONS));
    docs.push_back(xml(DLC_ANIMATIONS));
    Animations anims(docs);

    std::shared_ptr<AnimationSpec> walk = anims["walk"];
    checkStr(walk->name, "walk", "name");
    checkStr(walk->sheet->sheetPath, "img/effects/sheet.png", "sheet path");
    checkInt(walk->sheet->horizontalCount(), 5, "horizontalCount");
    checkInt(walk->sheet->verticalCount(), 2, "verticalCount");
    checkInt(walk->x, 1, "x");
    checkInt(walk->y, 1, "y counts from the bottom: 2 - 0 - 1");
    checkInt(walk->length, 4, "length");
    check(walk->time == 0.5f, "time per frame: 2 s / 4");
    check(walk->totalTime() == 2.0f, "totalTime");

    std::shared_ptr<AnimationSpec> longAnim = anims["long"];
    checkInt(longAnim->length, 5, "length capped at the sheet's width");
    check(longAnim->time == 0.2f, "time over the capped length");
    checkInt(longAnim->y, 0, "y 1 from the bottom");

    std::shared_ptr<AnimationSpec> empty = anims["empty"];
    checkInt(empty->length, 0, "a blank sheet: no frames");
    check(empty->time == 0.01f, "a zero-length animation: 0.01 s, no <time> needed");
    checkInt(empty->sheet->horizontalCount(), 0, "a blank sheet's counts are 0");

    check(!anims.getOrNull("unknownSheet"), "an unknown sheet: no animation");
    check(!anims.getOrNull("broken"), "a broken sheet: no animation");
    check(!anims.getOrNull("nope"), "getOrNull: none");
    checkThrows<std::invalid_argument>([&] { anims["nope"]; }, "get: none");

    // The second file replaced the sheet: the first file's animations keep
    // the one they were built with, the later ones get the new one
    checkStr(anims["walk2"]->sheet->sheetPath, "img/effects/sheet2.png", "a later sheet of the same name");
    checkStr(walk->sheet->sheetPath, "img/effects/sheet.png", "earlier animations keep theirs");

    std::string random = anims["explosion_random"]->name;
    check(random == "explosion_big2" || random == "explosion_big3" || random == "explosion_big4",
          "explosion_random: one of the big explosions");

    // Weapon animations
    auto gunIt = anims.weaponAnimations().find("gun");
    check(gunIt != anims.weaponAnimations().end(), "weapon animation");
    if (gunIt != anims.weaponAnimations().end()) {
        const Animations::WeaponAnimationSpec &gun = *gunIt->second;
        checkInt(gun.length, 5, "weapon length");
        checkInt(gun.y, 1, "weapon y");
        checkInt(gun.chargedFrame, 2, "chargedFrame");
        checkInt(gun.fireFrame, 3, "fireFrame");
        check(gun.mountPoint.x == 1 && gun.mountPoint.y == 2, "mountPoint");
        check(gun.firePoint.x == 10 && gun.firePoint.y == 5, "firePoint");
        checkInt(gun.chargeOffset, 3, "chargeOffset");
        check(gun.chargeImage == std::optional<std::string>("img/weapons/glow.png"), "chargeImage");
        check(gun.boostAnim() && gun.boostAnim()->name == "boostLater", "a boost animation from a later file");

        // fireIndex: from the charged frame to the end (3 frames)
        checkInt(gun.fireIndex(0, 1), 2, "fireIndex at the start");
        checkInt(gun.fireIndex(0.5f, 1), 3, "fireIndex half way");
        checkInt(gun.fireIndex(0.99f, 1), 4, "fireIndex near the end");
        checkInt(gun.fireIndex(5, 1), 4, "fireIndex after the end");
        checkInt(gun.fireIndex(-1, 1), 2, "fireIndex before the start");

        rendering::Image sheetImage(0, 0, 100, 40, nullptr);
        std::optional<rendering::Image> sprite = gun.spriteAt(sheetImage, 1);
        check(sprite && sprite->textureOffsetX == 20 && sprite->textureOffsetY == 20 && sprite->width == 20 &&
                  sprite->height == 20,
              "spriteAt: a frame of the sheet");
        check(!gun.spriteAt(sheetImage, 5), "spriteAt past the length");
    }
    auto plain = anims.weaponAnimations().at("plain");
    check(!plain->boostAnim(), "a boost animation that doesn't exist");
    check(!plain->chargeImage && plain->chargeOffset == 0, "no chargeImage, no charge");
    checkThrows<std::invalid_argument>([&] { plain->fireIndex(0, 1); }, "fireIndex with no frame after the charge");

    // Sprites: a frame of the sheet, cut to the image's height
    SpriteSheetSpec sheet("img/x.png", 20, 30, 100, 60);
    rendering::Image image(0, 0, 100, 25, nullptr);
    rendering::Image sprite = sheet.getSprite(image, 2, 1);
    check(sprite.textureOffsetX == 40 && sprite.textureOffsetY == 30 && sprite.height == 25,
          "getSprite: frame height cut to the image's");
    checkThrows<std::invalid_argument>([&] { sheet.getSprite(image, 5, 0); }, "getSprite past the sheet");
    checkThrows<std::invalid_argument>([&] { sheet.getSprite(image, 0, -1); }, "getSprite before the sheet");

    // Errors
    // std::runtime_error for what's missing (Kotlin's NullPointerException
    // and error()), std::invalid_argument for a bad number
    auto load = [](const std::string &text) {
        std::vector<pugi::xml_document> docs;
        docs.push_back(xml(text));
        Animations a(docs);
    };
    auto bad = [&](const std::string &text, const std::string &what) {
        checkThrows<std::runtime_error>([&] { load(text); }, what);
    };
    auto badNumber = [&](const std::string &text, const std::string &what) {
        checkThrows<std::invalid_argument>([&] { load(text); }, what);
    };
    bad("<FTL><other/></FTL>", "an unknown element");
    badNumber("<FTL><animSheet name=\"s\" w=\"1\" h=\"1\" fw=\"x\" fh=\"1\">a.png</animSheet></FTL>", "fw not a number");
    bad("<FTL><animSheet name=\"s\" h=\"1\" fw=\"1\" fh=\"1\">a.png</animSheet></FTL>", "no w");
    bad("<FTL><animSheet name=\"s\" w=\"2\" h=\"2\" fw=\"1\" fh=\"1\">a.png</animSheet>"
        "<anim name=\"a\"><sheet>s</sheet><desc length=\"1\" x=\"0\" y=\"0\"/></anim></FTL>",
        "no time");
    badNumber("<FTL><animSheet name=\"s\" w=\"2\" h=\"2\" fw=\"1\" fh=\"1\">a.png</animSheet>"
        "<anim name=\"a\"><sheet>s</sheet><desc length=\"1\" x=\"0\" y=\"0\"/><time>soon</time></anim></FTL>",
        "time not a number");
    bad("<FTL><anim name=\"a\"><desc length=\"1\" x=\"0\" y=\"0\"/></anim></FTL>", "no sheet");
    bad("<FTL><animSheet name=\"s\" w=\"2\" h=\"2\" fw=\"1\" fh=\"1\">a.png</animSheet>"
        "<weaponAnim name=\"w\"><sheet>s</sheet><desc length=\"2\" x=\"0\" y=\"0\"/><chargedFrame>0</chargedFrame>"
        "<fireFrame>1</fireFrame><firePoint x=\"0\" y=\"0\"/></weaponAnim></FTL>",
        "no mountPoint");
}

// ---- A real ftl.dat

double ms(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

void realData(const std::string &path) {
    auto vanilla = std::make_shared<VanillaDatafile>(path);
    Datafile df(vanilla);

    auto start = std::chrono::steady_clock::now();
    Translator en(df, "en");
    std::printf("ftl.dat: %u English strings in %.0f ms; continue is \"%s\"\n", unsigned(en.translations().size()),
                ms(start), en["continue"].c_str());
    check(en.translations().size() > 1000, "ftl.dat: the English text");
    check(en["continue"] != "could not find: continue", "ftl.dat: continue");

    start = std::chrono::steady_clock::now();
    Animations anims(df);
    std::printf("ftl.dat: %u animations and %u weapon animations in %.0f ms\n", unsigned(anims.animations().size()),
                unsigned(anims.weaponAnimations().size()), ms(start));
    check(anims.animations().size() > 100, "ftl.dat: the animations");
    check(anims.getOrNull("explosion_big2") != nullptr, "ftl.dat: explosion_big2");
}

} // namespace

int main(int argc, char **argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: data_test RESOURCES_DIR [ftl.dat]\n");
        return 2;
    }
    sys::XftlResources::opener = sys::XftlResources::directoryOpener(argv[1]);

    try {
        parsing();
        translator();
        animations();
        if (argc > 2)
            realData(argv[2]);
    } catch (const std::exception &e) {
        std::printf("FAIL: %s\n", e.what());
        failures++;
    }
    return failures == 0 ? 0 : 1;
}
