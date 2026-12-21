// Pocket Wormhole on the Vita: the engine's game (MainGame) in the Vita's
// game container (VitaGameContainer, VitaInput). What each part should show:
// docs/TESTING.md.
//
// It writes ux0:data/pocketwormhole/log.txt, anew each run, and reads
// ftl.dat from that folder: main() checks what the engine needs (vitaGL's
// shader compiler, the platform's paths, ftl.dat), sets vitaGL up, then
// runs the game until its Quit button.
#include <psp2/ctrl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/touch.h>
#include <vitaGL.h>

#include <cstdio>
#include <filesystem>
#include <optional>
#include <string>

#include "Log.h"
#include "VitaGameContainer.h"
#include "engine/game/MainGame.h"
#include "engine/sys/PlatformSpecific.h"
#include "engine/sys/XftlResources.h"
#include "version.h"

namespace {

using vita::logLine;
using vita::seconds;

const char *const DATA_DIR = "ux0:data/pocketwormhole";
const char *const LOG_PATH = "ux0:data/pocketwormhole/log.txt";
const char *const FTL_DAT_PATH = "ux0:data/pocketwormhole/ftl.dat";
// vitaGL compiles its shaders with the system's shader compiler, which the
// user extracts to one of these (the first is the usual place)
const char *const SHACCCG_PATHS[] = {"ur0:data/libshacccg.suprx", "ur0:data/external/libshacccg.suprx"};

const int SCREEN_W = 960;
const int SCREEN_H = 544;

bool exists(const char *path) {
    SceIoStat st;
    return sceIoGetstat(path, &st) >= 0;
}

[[noreturn]] void quit(int code) {
    logLine("quit");
    vita::closeLog();
    sceKernelExitProcess(code);
    for (;;) {
    }
}

// Logs the platform's paths and settings (sys/PlatformSpecific), and checks
// std::filesystem on the Vita. It creates nothing (findFtlDat, after it, may
// create the save folder).
void checkPlatform() {
    namespace fs = std::filesystem;
    xftl::sys::PlatformSpecific &platform = xftl::sys::PlatformSpecific::INSTANCE();
    logLine("platform: save folder %s", platform.saveGamePath().c_str());
    logLine("platform: profile %s", platform.saveProfilePath().c_str());
    logLine("platform: mods %s, ftl.dat path file %s, XML cache %s", platform.modsDirectory().c_str(),
            platform.ftlDatPathFile().c_str(), platform.xmlCacheDirectory().c_str());
    logLine("platform: touch UI %s, save transfer %s, running FTL %s", platform.isTouchUi() ? "yes" : "no",
            platform.saveTransfer() ? "yes" : "no", platform.findRunningInstanceDat() ? "found" : "none");

    std::error_code ec;
    bool dat = fs::exists(xftl::sys::VitaPlatform::instance().baseDir / "ftl.dat", ec);
    bool saves = fs::exists(platform.saveGamePath(), ec);
    logLine("std::filesystem: ftl.dat %s, save folder %s", dat ? "found" : "missing", saves ? "found" : "missing");
}

// The Vita's side of the Android app's MainActivity, which asks the user for
// ftl.dat when the engine's MainGame::findFtlDat finds none, copies it, and
// points ftl-path.txt at the copy. Here the user copies ftl.dat to
// ux0:data/pocketwormhole/ instead, so when findFtlDat finds none but that
// file is there, ftl-path.txt is pointed at it (the save folder is created
// if needed). False when there's no ftl.dat; throws what findFtlDat throws.
bool findFtlDat() {
    xftl::sys::PlatformSpecific &platform = xftl::sys::PlatformSpecific::INSTANCE();
    const std::string pathFile = platform.ftlDatPathFile().string();
    if (std::optional<std::filesystem::path> path = xftl::game::MainGame::findFtlDat()) {
        logLine("ftl.dat: %s, from %s", path->c_str(), pathFile.c_str());
        return true;
    }
    if (!exists(FTL_DAT_PATH)) {
        logLine("ftl.dat: missing (%s, and none in %s)", FTL_DAT_PATH, pathFile.c_str());
        return false;
    }

    std::error_code ec;
    std::filesystem::create_directories(platform.saveGamePath(), ec);
    std::FILE *f = std::fopen(pathFile.c_str(), "wb");
    bool written = f && std::fputs(FTL_DAT_PATH, f) >= 0;
    if (f && std::fclose(f) != 0)
        written = false;
    if (written)
        logLine("ftl.dat: %s, now written in %s", FTL_DAT_PATH, pathFile.c_str());
    else
        logLine("ftl.dat: can't write %s", pathFile.c_str());
    return true;
}

} // namespace

int main() {
    sceIoMkdir(DATA_DIR, 0777);
    vita::openLog(LOG_PATH);
    logLine("Pocket Wormhole %s", PW_VERSION);

    const char *shacccg = nullptr;
    for (const char *path : SHACCCG_PATHS) {
        if (exists(path)) {
            shacccg = path;
            break;
        }
    }
    if (!shacccg) {
        // Nothing can be drawn without it: say so in the log, then leave
        logLine("libshacccg: missing (%s)", SHACCCG_PATHS[0]);
        sceKernelDelayThread(5 * 1000 * 1000);
        quit(1);
    }
    logLine("libshacccg: found (%s)", shacccg);

    checkPlatform();
    // Without ftl.dat, the game opens its datafile selection
    try {
        findFtlDat();
    } catch (const std::exception &e) {
        logLine("ftl.dat: %s", e.what());
    }

    SceKernelFreeMemorySizeInfo mem{};
    mem.size = sizeof mem;
    sceKernelGetFreeMemorySize(&mem);
    logLine("memory free: user %u KB, cdram %u KB, phycont %u KB", unsigned(mem.size_user) / 1024,
            unsigned(mem.size_cdram) / 1024, unsigned(mem.size_phycont) / 1024);

    // vitaGL takes all free memory but 16 MB for its pools. Cached, they
    // take 0.3 s to allocate; uncached (its default), the kernel clears
    // them at a tenth of the speed: 3.4 s for 200 MB (measured on
    // 2026-12-20, docs/TODO.md). No multisampling: plain vglInit asks for
    // 4x, which a 2D game doesn't need.
    double glStart = seconds();
    vglUseCachedMem(GL_TRUE);
    vglInitExtended(0x100000, SCREEN_W, SCREEN_H, 0x1000000, SCE_GXM_MULTISAMPLE_NONE);
    logLine("vitaGL: ready in %.0f ms", (seconds() - glStart) * 1000);

    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);

    // The engine's resources (its shaders, fonts...) are in the vpk
    xftl::sys::XftlResources::opener = xftl::sys::XftlResources::directoryOpener("app0:resources");

    // The base GL state, as the parent's AndroidGameContainer sets it up
    glDisable(GL_DEPTH_TEST);
    glClearColor(0, 0, 0, 0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    bool ran;
    {
        xftl::game::MainGame game({});
        vita::VitaGameContainer container(game);
        ran = container.run();
    }
    if (!ran)
        sceKernelDelayThread(5 * 1000 * 1000);
    quit(ran ? 0 : 1);
}
