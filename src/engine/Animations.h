// Port of app/src/main/java/xyz/znix/xftl/Animations.kt (Animations, its
// WeaponAnimationSpec and SpriteSheetSpec), ported up to the parent's commit
// in UPSTREAM_PORTED.
//
// Not ported yet: WeaponAnimationSpec's spriteAt(game, i) and
// getChargedImage, which need InGameState (game/).
//
// The specs are shared (shared_ptr), as Kotlin's objects: an animation and
// its sheet, a weapon animation and its boost animation. SpriteSheetSpec is
// declared outside Animations, so that AnimationSpec.h can name it, and
// Animations::SpriteSheetSpec is the same class.
#pragma once

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "engine/math/ConstPoint.h"
#include "engine/rendering/Image.h"
#include "pugixml.hpp"

namespace xftl {

class AnimationSpec;
class Datafile;

class SpriteSheetSpec {
public:
    SpriteSheetSpec(std::string sheetPath, int frameWidth, int frameHeight, int sheetWidth, int sheetHeight)
        : sheetPath(std::move(sheetPath)), frameWidth(frameWidth), frameHeight(frameHeight), sheetWidth(sheetWidth),
          sheetHeight(sheetHeight) {}

    // Read-only in Kotlin (val)
    std::string sheetPath;
    int frameWidth, frameHeight;
    int sheetWidth, sheetHeight;

    // Note that mods (tested with 'Alpha_-_The_sM_Polish_Kit_for_1.6') can
    // have blank sprite sheets.
    int verticalCount() const;
    int horizontalCount() const;

    // Throws std::invalid_argument if x or y is outside the sheet
    rendering::Image getSprite(const rendering::Image &sheetImage, int x, int y) const;
};

class Animations {
public:
    using SpriteSheetSpec = xftl::SpriteSheetSpec;

    class WeaponAnimationSpec {
    public:
        WeaponAnimationSpec(std::shared_ptr<SpriteSheetSpec> sheet, int x, int y, int length, int chargedFrame,
                            int fireFrame, math::ConstPoint mountPoint, math::ConstPoint firePoint,
                            std::optional<std::string> chargeImage, int chargeOffset,
                            std::optional<std::string> boostAnimName)
            : sheet(std::move(sheet)), x(x), y(y), length(length), chargedFrame(chargedFrame), fireFrame(fireFrame),
              mountPoint(mountPoint), firePoint(firePoint), chargeImage(std::move(chargeImage)),
              chargeOffset(chargeOffset), boostAnimName_(std::move(boostAnimName)) {}

        // Read-only in Kotlin (val)
        std::shared_ptr<SpriteSheetSpec> sheet;
        int x, y, length, chargedFrame, fireFrame;
        math::ConstPoint mountPoint, firePoint;
        std::optional<std::string> chargeImage;

        /**
         * For charge weapons, this is how far the firing point moves for each projectile.
         */
        int chargeOffset;

        /**
         * For charge weapons and weapons that improve over time, this has the
         * lights that indicate their progress.
         */
        const std::shared_ptr<AnimationSpec> &boostAnim() const { return boostAnim_; }

        // nullopt for a frame past the animation's
        std::optional<rendering::Image> spriteAt(const rendering::Image &spriteSheet, int i) const;

        /**
         * This finds what frame of the firing animation should be shown at a given
         * [time] after the firing animation started.
         *
         * [duration] is the time the animation is supposed to last, and should
         * be either [PROJECTILE_WEAPON_FIRE_TIME] or [BOMB_FIRE_TIME] to match FTL.
         */
        // Throws std::invalid_argument if no frame follows the charged one
        int fireIndex(float time, float duration) const;

        void finishLoading(const Animations &animations);

    private:
        std::optional<std::string> boostAnimName_;
        std::shared_ptr<AnimationSpec> boostAnim_;
    };

    // Each document is changed (a <time> is added to each weaponAnim, as
    // Kotlin does). Throws std::runtime_error for an unknown element or a
    // missing value, std::invalid_argument for a number that isn't one.
    explicit Animations(std::vector<pugi::xml_document> &specifications);

    // Also throws what Datafile's get and parseXML throw
    explicit Animations(Datafile &df);

    const std::unordered_map<std::string, std::shared_ptr<AnimationSpec>> &animations() const { return animations_; }
    const std::unordered_map<std::string, std::shared_ptr<WeaponAnimationSpec>> &weaponAnimations() const {
        return weaponAnimations_;
    }

    // nullptr for none (Kotlin's null). explosion_random gives one of the
    // big explosions, at random
    std::shared_ptr<AnimationSpec> getOrNull(const std::string &name) const;

    // Throws std::invalid_argument for none
    std::shared_ptr<AnimationSpec> operator[](const std::string &name) const;

    // Sheets that can't be loaded as-is.
    //
    // Note that 'artillery_fed' is deliberately NOT in this list. It's a
    // 1x1 blank (transparent) image used by the vanilla Federation
    // artillery launchers (ARTILLERY_FED and ARTILLERY_FED_C), and its
    // declared 400x100/frame 40x100 geometry has to be kept so the weapon
    // animation resolves. Skipping it made the artillery system fall back
    // to the nullResource 'missing image' warning triangle.
    static const std::unordered_set<std::string> TMP_BROKEN_IMAGES;

    // How long it takes a weapon animation to play from the charged frame to the end.
    // These were reverse-engineered from vanilla FTL.
    // Note beams have their own unrelated logic.
    // TODO should also be 1sec for charge weapons?
    static constexpr float PROJECTILE_WEAPON_FIRE_TIME = 0.25f;
    static constexpr float BOMB_FIRE_TIME = 1.0f;

private:
    void load(pugi::xml_document &doc);
    std::shared_ptr<SpriteSheetSpec> buildSheet(const pugi::xml_node &elem, const std::optional<std::string> &name);
    std::shared_ptr<AnimationSpec> buildAnimation(const pugi::xml_node &xml, const std::string &name);
    std::shared_ptr<WeaponAnimationSpec> buildWeaponAnimation(pugi::xml_node xml);

    std::unordered_map<std::string, std::shared_ptr<SpriteSheetSpec>> sheets_;
    std::unordered_map<std::string, std::shared_ptr<AnimationSpec>> animations_;
    std::unordered_map<std::string, std::shared_ptr<WeaponAnimationSpec>> weaponAnimations_;
};

} // namespace xftl
