// Pocket Wormhole's first Vita app: a test of the chain (build, copy, start,
// test) and of the parts the engine will use: vitaGL, the controls, the front
// touch screen and the card. The engine's C++ port will take its place
// (docs/TODO.md). What each part should show: docs/TESTING.md, T1 to T4.
//
// It writes ux0:data/pocketwormhole/log.txt, anew each run, and reads
// ftl.dat from that folder. The screen:
//   green  ftl.dat read             amber  no ftl.dat
//   red    ftl.dat can't be read
// A white square follows the left stick and jumps to a finger. START quits.
#include <psp2/ctrl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/touch.h>
#include <vitaGL.h>

#include <cstdarg>
#include <memory>
#include <optional>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "engine/Datafile.h"
#include "engine/game/MainGame.h"
#include "engine/sys/PlatformSpecific.h"
#include "version.h"

namespace {

const char *const DATA_DIR = "ux0:data/pocketwormhole";
const char *const LOG_PATH = "ux0:data/pocketwormhole/log.txt";
const char *const FTL_DAT_PATH = "ux0:data/pocketwormhole/ftl.dat";
// vitaGL compiles its shaders with the system's shader compiler, which the
// user extracts to one of these (the first is the usual place)
const char *const SHACCCG_PATHS[] = {"ur0:data/libshacccg.suprx", "ur0:data/external/libshacccg.suprx"};

const int SCREEN_W = 960;
const int SCREEN_H = 544;
const float SQUARE = 48.0f;

FILE *logFile = nullptr;

double seconds() { return sceKernelGetProcessTimeWide() / 1e6; }

// One line, written through at once so that a crash or a kill keeps it.
// The Vita's C library knows no %zu (it printed "zu" on 2026-12-20) nor,
// likely, %llu: cast sizes to unsigned and print them with %u.
void logLine(const char *fmt, ...) {
    if (!logFile)
        return;
    std::fprintf(logFile, "[%8.3f] ", seconds());
    va_list args;
    va_start(args, fmt);
    std::vfprintf(logFile, fmt, args);
    va_end(args);
    std::fputc('\n', logFile);
    std::fflush(logFile);
}

bool exists(const char *path) {
    SceIoStat st;
    return sceIoGetstat(path, &st) >= 0;
}

[[noreturn]] void quit(int code) {
    logLine("quit");
    if (logFile)
        std::fclose(logFile);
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

enum class DataState { Read, Missing, Broken };

DataState checkData() {
    try {
        if (!findFtlDat())
            return DataState::Missing;
        double start = seconds();
        std::shared_ptr<xftl::VanillaDatafile> vanilla = xftl::VanillaDatafile::createWithDefaultPath();
        xftl::Datafile df(vanilla);
        logLine("ftl.dat: %u files, indexed in %.0f ms", unsigned(df.getAllFiles().size()), (seconds() - start) * 1000);

        const xftl::FTLFile *blueprints = df.getOrNull("data/blueprints.xml");
        if (!blueprints) {
            logLine("ftl.dat: no data/blueprints.xml");
            return DataState::Broken;
        }
        start = seconds();
        pugi::xml_document doc = df.parseXML(*blueprints);
        unsigned elements = 0;
        for (pugi::xml_node child : doc.document_element().children()) {
            if (child.type() == pugi::node_element)
                elements++;
        }
        logLine("ftl.dat: data/blueprints.xml parsed in %.0f ms: <%s> with %u elements", (seconds() - start) * 1000,
                doc.document_element().name(), elements);

        // Every XML file, to see how fast the Vita reads and parses them
        // (the engine will parse a good part of them at start)
        unsigned count = 0, kb = 0;
        double readTime = 0, parseTime = 0;
        for (const xftl::FTLFile *file : df.getAllFiles()) {
            const std::string &name = file->name;
            if (name.size() < 4 || name.compare(name.size() - 4, 4, ".xml") != 0)
                continue;
            double t0 = seconds();
            std::vector<uint8_t> bytes = df.read(*file);
            double t1 = seconds();
            pugi::xml_document xml;
            xml.load_buffer(bytes.data(), bytes.size());
            parseTime += seconds() - t1;
            readTime += t1 - t0;
            kb += unsigned(bytes.size() / 1024);
            count++;
        }
        logLine("ftl.dat: %u XML files (%u KB): read in %.0f ms, parsed in %.0f ms", count, kb, readTime * 1000,
                parseTime * 1000);
    } catch (const std::exception &e) {
        logLine("ftl.dat: can't read it: %s", e.what());
        return DataState::Broken;
    }
    return DataState::Read;
}

struct Button {
    unsigned mask;
    const char *name;
};

const Button BUTTONS[] = {
    {SCE_CTRL_CROSS, "CROSS"}, {SCE_CTRL_CIRCLE, "CIRCLE"}, {SCE_CTRL_SQUARE, "SQUARE"},
    {SCE_CTRL_TRIANGLE, "TRIANGLE"}, {SCE_CTRL_UP, "UP"}, {SCE_CTRL_DOWN, "DOWN"},
    {SCE_CTRL_LEFT, "LEFT"}, {SCE_CTRL_RIGHT, "RIGHT"}, {SCE_CTRL_LTRIGGER, "L"},
    {SCE_CTRL_RTRIGGER, "R"}, {SCE_CTRL_SELECT, "SELECT"}, {SCE_CTRL_START, "START"},
};

void square(float x, float y) {
    float h = SQUARE / 2;
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x - h, y - h);
    glVertex2f(x + h, y - h);
    glVertex2f(x + h, y + h);
    glVertex2f(x - h, y + h);
    glEnd();
}

float clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

} // namespace

int main() {
    sceIoMkdir(DATA_DIR, 0777);
    logFile = std::fopen(LOG_PATH, "w");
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
    DataState data = checkData();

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

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrthof(0, SCREEN_W, SCREEN_H, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    switch (data) {
    case DataState::Read: glClearColor(0.10f, 0.50f, 0.20f, 1.0f); break;    // green
    case DataState::Missing: glClearColor(0.80f, 0.50f, 0.05f, 1.0f); break; // amber
    case DataState::Broken: glClearColor(0.70f, 0.10f, 0.10f, 1.0f); break;  // red
    }

    float x = SCREEN_W / 2.0f, y = SCREEN_H / 2.0f;
    unsigned previous = 0;
    bool touching = false;
    unsigned frames = 0;
    bool shown = false;
    double fpsStart = seconds();

    for (;;) {
        SceCtrlData pad{};
        sceCtrlPeekBufferPositive(0, &pad, 1);

        unsigned pressed = pad.buttons & ~previous;
        previous = pad.buttons;
        for (const Button &b : BUTTONS) {
            if (pressed & b.mask)
                logLine("press %s", b.name);
        }
        if (pressed & SCE_CTRL_START)
            quit(0);

        // The left stick, with a dead zone around its centre
        int dx = pad.lx - 128, dy = pad.ly - 128;
        if (dx * dx + dy * dy > 30 * 30) {
            x += dx / 128.0f * 8.0f;
            y += dy / 128.0f * 8.0f;
        }

        // The front touch screen counts 1920x1088 for the 960x544 screen
        SceTouchData touch{};
        sceTouchPeek(SCE_TOUCH_PORT_FRONT, &touch, 1);
        if (touch.reportNum > 0) {
            x = touch.report[0].x / 2.0f;
            y = touch.report[0].y / 2.0f;
            if (!touching)
                logLine("touch %.0f %.0f", x, y);
        }
        touching = touch.reportNum > 0;

        x = clamp(x, SQUARE / 2, SCREEN_W - SQUARE / 2);
        y = clamp(y, SQUARE / 2, SCREEN_H - SQUARE / 2);

        glClear(GL_COLOR_BUFFER_BIT);
        square(x, y);
        vglSwapBuffers(GL_FALSE);
        // The first frame waits for vitaGL's splash screen to fade out (1 s)
        if (!shown) {
            logLine("first frame");
            shown = true;
        }

        // The frame rate, every 10 s
        frames++;
        double now = seconds();
        if (now - fpsStart >= 10.0) {
            logLine("fps %.1f", frames / (now - fpsStart));
            frames = 0;
            fpsStart = now;
        }
    }
}
