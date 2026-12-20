// Port of app/src/main/java/xyz/znix/xftl/sys/PlatformSpecific.kt
// (PlatformSpecific, PlatformSpecific.SaveTransfer), ported up to the
// parent's commit in UPSTREAM_PORTED.
//
// The Kotlin file's AndroidPlatform, the Android app's platform, is replaced
// by VitaPlatform: the Vita's.
#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <vector>

namespace xftl::sys {

// A sealed interface in Kotlin: VitaPlatform is its only implementation here.
class PlatformSpecific {
public:
    virtual ~PlatformSpecific() = default;

    /**
     * The directory the user's saves should be stored in.
     */
    virtual std::filesystem::path saveGamePath() const = 0;

    virtual std::filesystem::path saveProfilePath() const;
    virtual std::filesystem::path modsDirectory() const { return saveGamePath() / "mods"; }

    /**
     * The path to a text file, containing the path of the ftl.dat file.
     */
    virtual std::filesystem::path ftlDatPathFile() const { return saveGamePath() / "ftl-path.txt"; }

    /**
     * The path to a directory, where the cache for modded XML files is stored.
     */
    virtual std::filesystem::path xmlCacheDirectory() const { return saveGamePath() / "mod-xml-cache"; }

    /**
     * Look through the OS's running processes, to find FTL.
     *
     * If it's running, find the path to it's ftl.dat file.
     */
    virtual std::optional<std::filesystem::path> findRunningInstanceDat() const = 0;

    /**
     * True when the game is driven by a touch screen, so the UI should
     * offer touch-friendly affordances (eg the iPad port's auto-pause +
     * room-selection mode when crew are selected).
     */
    virtual bool isTouchUi() const { return false; }

    /**
     * Transfer a vanilla-format continue.sav between the app and a
     * user-chosen location.
     */
    class SaveTransfer {
    public:
        virtual ~SaveTransfer() = default;

        /** Ask the user for a destination and write [bytes] (a continue.sav). */
        virtual void exportSave(const std::vector<uint8_t> &bytes) = 0;

        /** Ask the user to pick a continue.sav; [onResult] receives its
         * bytes, or nullopt if the user cancelled. May be invoked on any
         * thread. */
        virtual void importSave(std::function<void(std::optional<std::vector<uint8_t>>)> onResult) = 0;
    };

    /**
     * Hooks for moving saves in and out of the game on platforms where the
     * save directory isn't directly user-accessible (Android's SAF). Null on
     * platforms that expose the save directory directly (desktop), in which
     * case UIs should hide their transfer affordances.
     */
    virtual SaveTransfer *saveTransfer() const { return nullptr; }

    // Kotlin's companion object: INSTANCE, the platform the game runs on
    static PlatformSpecific &INSTANCE();

    /**
     * Points the platform at its base directory, where its files are (the
     * saves go in its ProjectWormhole folder). On the Vita there's no need
     * to call it: VitaPlatform starts on ux0:data/pocketwormhole. The PC
     * tests point it at a folder of their own.
     */
    static void setBaseDir(const std::filesystem::path &path);
};

/**
 * Vita platform support: the game's files (ftl.dat, the saves, mods) live in
 * ux0:data/pocketwormhole, which VitaShell and FTP reach directly.
 *
 * In place of the Kotlin file's AndroidPlatform. As there:
 * - the saves are in its ProjectWormhole folder, with the same names;
 * - isTouchUi: the Vita's front touch screen, at about a phone's size, is
 *   what the parent's touch UI is made for (the buttons come on top);
 * - findRunningInstanceDat: no FTL runs beside the game.
 * Unlike there, no saveTransfer: the save folder is reachable as it is.
 */
class VitaPlatform : public PlatformSpecific {
public:
    static VitaPlatform &instance();

    std::filesystem::path baseDir{"ux0:data/pocketwormhole"};

    bool isTouchUi() const override { return true; }

    std::filesystem::path saveGamePath() const override { return baseDir / "ProjectWormhole"; }

    std::optional<std::filesystem::path> findRunningInstanceDat() const override { return std::nullopt; }
};

} // namespace xftl::sys
