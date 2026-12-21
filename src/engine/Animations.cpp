// Port of app/src/main/java/xyz/znix/xftl/Animations.kt, ported up to the
// parent's commit in UPSTREAM_PORTED.
#include "engine/Animations.h"

#include <algorithm>
#include <cstdio>
#include <random>
#include <stdexcept>

#include "engine/AnimationSpec.h"
#include "engine/Datafile.h"
#include "engine/JDOM.h"
#include "engine/Kotlin.h"
#include "engine/Utils.h"

namespace xftl {

namespace {

// The parent's Random.Default, for explosion_random
std::minstd_rand &random() {
    static std::minstd_rand generator{std::random_device{}()};
    return generator;
}

int intAttribute(const pugi::xml_node &elem, const char *name) {
    return kt::parseInt(jdom::require(jdom::getAttributeValue(elem, name), name));
}

} // namespace

// ---- SpriteSheetSpec

int SpriteSheetSpec::verticalCount() const { return frameHeight == 0 ? 0 : kt::divide(sheetHeight, frameHeight); }

int SpriteSheetSpec::horizontalCount() const { return frameWidth == 0 ? 0 : kt::divide(sheetWidth, frameWidth); }

rendering::Image SpriteSheetSpec::getSprite(const rendering::Image &sheetImage, int x, int y) const {
    if (x < 0 || x >= horizontalCount() || y < 0 || y >= verticalCount())
        throw std::invalid_argument("Failed requirement.");

    // Some images, most notably some bombs, have frame heights in the XML set that are greater than
    // the image height. This was causing all sorts of trouble, most notably that bombs were shifted
    // down a bit and the bottom part of their images were cut off.
    int effectiveFrameHeight = std::min(frameHeight, sheetImage.height);

    return sheetImage.getSubImage(x * frameWidth, y * frameHeight, frameWidth, effectiveFrameHeight);
}

// ---- Animations

const std::unordered_set<std::string> Animations::TMP_BROKEN_IMAGES = {"explosion_big1", "room_touch2x2",
                                                                      "room_touch2x1"};

Animations::Animations(std::vector<pugi::xml_document> &specifications) {
    for (pugi::xml_document &spec : specifications)
        load(spec);
}

namespace {

std::vector<pugi::xml_document> animationFiles(Datafile &df) {
    std::vector<pugi::xml_document> files;
    files.push_back(df.parseXML(df["data/animations.xml"]));
    files.push_back(df.parseXML(df["data/dlcAnimations.xml"]));
    return files;
}

} // namespace

Animations::Animations(Datafile &df) {
    std::vector<pugi::xml_document> files = animationFiles(df);
    for (pugi::xml_document &spec : files)
        load(spec);
}

void Animations::load(pugi::xml_document &doc) {
    // Parse everything
    // Sadly, duplicate sprite sheets exist in vanilla (eg for the ion bomb,
    // where both the projectile and launcher have the same name). Animations
    // will then use whatever one is used last, which means we have to parse
    // everything in one big loop.
    // (Kotlin stores an element without a name under the key null, which no
    // lookup reaches: here it's built, then left out.)
    for (pugi::xml_node elem : jdom::getChildren(doc.document_element())) {
        std::string element = elem.name();
        std::optional<std::string> name = jdom::getAttributeValue(elem, "name");
        if (element == "animSheet") {
            std::shared_ptr<SpriteSheetSpec> sheet = buildSheet(elem, name);
            if (sheet && name)
                sheets_[*name] = sheet;
        } else if (element == "anim") {
            std::shared_ptr<AnimationSpec> animation = buildAnimation(elem, name.value_or("null"));
            if (animation && name)
                animations_[*name] = animation;
        } else if (element == "weaponAnim") {
            std::shared_ptr<WeaponAnimationSpec> weapon = buildWeaponAnimation(elem);
            if (weapon && name)
                weaponAnimations_[*name] = weapon;
        } else {
            throw std::runtime_error("Invalid element name '" + element + "' in animations XML");
        }
    }

    // Late-bind the weapon animations to their boost animations
    for (auto &weapon : weaponAnimations_)
        weapon.second->finishLoading(*this);
}

std::shared_ptr<SpriteSheetSpec> Animations::buildSheet(const pugi::xml_node &elem,
                                                        const std::optional<std::string> &name) {
    // These have image sizes which don't match the XML, and don't work
    // with the engine's sprite sheet handling.
    if (name && TMP_BROKEN_IMAGES.count(*name))
        return nullptr;

    // The filename is the text inside the element
    std::string path = "img/" + jdom::getTextTrim(elem);

    int imgWidth = requireAttributeValueInt(elem, "w");
    int imgHeight = requireAttributeValueInt(elem, "h");

    int frameWidth = intAttribute(elem, "fw");
    int frameHeight = intAttribute(elem, "fh");

    return std::make_shared<SpriteSheetSpec>(path, frameWidth, frameHeight, imgWidth, imgHeight);
}

std::shared_ptr<AnimationSpec> Animations::buildAnimation(const pugi::xml_node &xml, const std::string &name) {
    std::string sheetName = jdom::getTextTrim(jdom::require(jdom::getChild(xml, "sheet"), "sheet"));

    // Skip the broken animation files
    if (TMP_BROKEN_IMAGES.count(sheetName))
        return nullptr;

    auto sheetIt = sheets_.find(sheetName);
    if (sheetIt == sheets_.end()) {
        std::printf("[warn] Unknown animation sheet '%s' for animation '%s'\n", sheetName.c_str(), name.c_str());
        return nullptr;
    }
    std::shared_ptr<SpriteSheetSpec> sheet = sheetIt->second;

    pugi::xml_node desc = jdom::require(jdom::getChild(xml, "desc"), "desc");

    int length = intAttribute(desc, "length");
    int x = intAttribute(desc, "x");
    int y = sheet->verticalCount() - intAttribute(desc, "y") - 1;

    // The chargeion_charge animation claims to be four frames long,
    // but it's really only three frames long if you look at the image,
    // or the width/framewidth values.
    int realLength = std::min(length, sheet->horizontalCount());

    // Convert from per-cycle to per-frame
    // Special handling for zero-length animations, for the artillery_blank
    // one in the mod 'Alpha_-_The_sM_Polish_Kit_for_1.6'
    float time;
    if (realLength == 0)
        time = 0.01f; // Avoid further divide-by-zero errors
    else
        time = kt::parseFloat(jdom::getTextTrim(jdom::require(jdom::getChild(xml, "time"), "time"))) /
               float(realLength);

    return std::make_shared<AnimationSpec>(sheet, name, x, y, realLength, time);
}

std::shared_ptr<Animations::WeaponAnimationSpec> Animations::buildWeaponAnimation(pugi::xml_node xml) {
    // Add this here since weapon animations don't have time elements
    // Supply some fixed name that'll be easy to identify if this somehow
    // ends up being used - it shouldn't, we throw it away very soon.
    xml.append_child("time").text().set("-1");
    std::shared_ptr<AnimationSpec> anim = buildAnimation(xml, "<unnamed-weapon-anim>");
    if (!anim)
        return nullptr;

    int chargedFrame = kt::parseInt(jdom::getTextTrim(jdom::require(jdom::getChild(xml, "chargedFrame"), "chargedFrame")));
    int fireFrame = kt::parseInt(jdom::getTextTrim(jdom::require(jdom::getChild(xml, "fireFrame"), "fireFrame")));

    math::ConstPoint mountPoint = Utils::parsePosElem(jdom::getChild(xml, "mountPoint"));
    math::ConstPoint firePoint = Utils::parsePosElem(jdom::getChild(xml, "firePoint"));
    std::optional<std::string> charge = jdom::getAttributeValue(jdom::getChild(xml, "firePoint"), "charge");
    int chargeOffset = charge ? kt::parseInt(*charge) : 0;

    std::optional<std::string> chargeImage = jdom::getChildTextTrim(xml, "chargeImage");
    if (chargeImage)
        chargeImage = "img/" + *chargeImage;

    // The boost animation, unlike the animation sheet, references the
    // last animation that was defined. Thus you can reference the boost
    // animation before it's declared.
    // Thus we have to reference it by name, instead of looking it up,
    // and then resolve it at the end.
    std::optional<std::string> boostAnim = jdom::getChildTextTrim(xml, "boost");

    return std::make_shared<WeaponAnimationSpec>(anim->sheet, anim->x, anim->y, anim->length, chargedFrame, fireFrame,
                                                 mountPoint, firePoint, chargeImage, chargeOffset, boostAnim);
}

std::shared_ptr<AnimationSpec> Animations::getOrNull(const std::string &name) const {
    if (name == "explosion_random") {
        static const char *const test[] = {"explosion_big2", "explosion_big3", "explosion_big4"};
        return (*this)[test[std::uniform_int_distribution<int>(0, 2)(random())]];
    }

    auto it = animations_.find(name);
    return it == animations_.end() ? nullptr : it->second;
}

std::shared_ptr<AnimationSpec> Animations::operator[](const std::string &name) const {
    std::shared_ptr<AnimationSpec> animation = getOrNull(name);
    if (!animation)
        throw std::invalid_argument("Cannot find animation " + name);
    return animation;
}

// ---- WeaponAnimationSpec

std::optional<rendering::Image> Animations::WeaponAnimationSpec::spriteAt(const rendering::Image &spriteSheet,
                                                                         int i) const {
    // Some weapons from Multiverse have invalid charged frame indices,
    // and handling it here makes us more tolerant to invalid indices
    // coming from other places too.
    if (i >= length)
        return std::nullopt;

    return sheet->getSprite(spriteSheet, x + i, y);
}

int Animations::WeaponAnimationSpec::fireIndex(float time, float duration) const {
    float progress = time / duration;

    int startFrame = chargedFrame;
    int fireLength = length - startFrame;

    // coerceIn(0 until fireLength) throws for an empty range
    if (fireLength <= 0)
        throw std::invalid_argument("Cannot coerce value to an empty range: maximum " + std::to_string(fireLength - 1) +
                                    " is less than minimum 0.");
    return std::clamp(kt::toInt(progress * float(fireLength)), 0, fireLength - 1) + startFrame;
}

void Animations::WeaponAnimationSpec::finishLoading(const Animations &animations) {
    if (!boostAnimName_)
        return;

    boostAnim_ = animations.getOrNull(*boostAnimName_);
    if (!boostAnim_)
        std::printf("[WARN] Invalid boost animation '%s', not found.\n", boostAnimName_->c_str());
}

} // namespace xftl
