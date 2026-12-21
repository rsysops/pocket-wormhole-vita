// Pocket Wormhole's first Vita app: a test of the chain (build, copy, start,
// test) and of the parts the engine will use: vitaGL, the controls, the front
// touch screen and the card. The engine's C++ port will take its place
// (docs/TODO.md). What each part should show: docs/TESTING.md, T1 to T4.
//
// It writes ux0:data/pocketwormhole/log.txt, anew each run, and reads
// ftl.dat from that folder. It draws with the engine's renderer (Graphics):
//   FTL's main menu picture, from ftl.dat: at 1:1 (its top-left 960x544),
//                    or scaled to the screen; TRIANGLE switches
//   text in FTL's fonts, from ftl.dat, top-left (HL2 twice its size, HL2
//                    paired with HL1, JustinFont12Bold wrapped), and the
//                    square's place under it
//   the game's text (Translator, English) and an explosion (Animations)
//                    from ftl.dat, under the text and on the right
//   amber  no ftl.dat               red  ftl.dat can't be read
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
#include "engine/AnimationSpec.h"
#include "engine/Animations.h"
#include "engine/SILFontLoader.h"
#include "engine/Translator.h"
#include "engine/game/MainGame.h"
#include "engine/rendering/Graphics.h"
#include "engine/rendering/Image.h"
#include "engine/rendering/ShaderProgramme.h"
#include "engine/sys/ResourceContext.h"
#include "engine/sys/XftlResources.h"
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

// ftl.dat, kept open once checkData has read it
std::unique_ptr<xftl::Datafile> datafile;

// The picture the app shows, and its size in the game's 1280x720
const char *const MENU_IMAGE = "img/main_menus/main_base2.png";
const int GAME_W = 1280;

DataState checkData() {
    try {
        if (!findFtlDat())
            return DataState::Missing;
        double start = seconds();
        std::shared_ptr<xftl::VanillaDatafile> vanilla = xftl::VanillaDatafile::createWithDefaultPath();
        datafile = std::make_unique<xftl::Datafile>(vanilla);
        xftl::Datafile &df = *datafile;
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

    // The engine's resources (its shaders) are in the vpk
    xftl::sys::XftlResources::opener = xftl::sys::XftlResources::directoryOpener("app0:resources");

    // The base GL state, as the parent's AndroidGameContainer sets it up,
    // and the engine's drawing in screen pixels
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    xftl::rendering::ShaderProgramme::SHADER_SCREEN_SIZE.x = SCREEN_W;
    xftl::rendering::ShaderProgramme::SHADER_SCREEN_SIZE.y = SCREEN_H;
    xftl::rendering::Graphics g;
    g.markCurrentImageTransformSource();

    xftl::rendering::Colour background = xftl::rendering::Colour(0.10f, 0.50f, 0.20f); // green
    if (data == DataState::Missing)
        background = xftl::rendering::Colour(0.80f, 0.50f, 0.05f); // amber
    else if (data == DataState::Broken)
        background = xftl::rendering::Colour(0.70f, 0.10f, 0.10f); // red

    // FTL's main menu picture, from ftl.dat
    xftl::sys::ResourceContext resources;
    std::optional<xftl::rendering::Image> menu;
    if (datafile) {
        try {
            double start = seconds();
            menu = datafile->readImage(resources, (*datafile)[MENU_IMAGE]);
            logLine("image: %s, %dx%d (texture %dx%d), loaded in %.0f ms", MENU_IMAGE, menu->width, menu->height,
                    menu->texture->rawTextureWidth, menu->texture->rawTextureHeight, (seconds() - start) * 1000);
        } catch (const std::exception &e) {
            logLine("image: %s: %s", MENU_IMAGE, e.what());
        }
    }
    // FTL's fonts, from ftl.dat: HL2 twice its size (as the hangar's
    // titles), HL2 paired with HL1 (the damage text's way), JustinFont12Bold
    std::unique_ptr<xftl::SILFontLoader> hl1, hl2, title, justin;
    if (datafile) {
        auto loadFont = [&](const char *path) -> std::unique_ptr<xftl::SILFontLoader> {
            try {
                double start = seconds();
                auto font = std::make_unique<xftl::SILFontLoader>(resources, *datafile, (*datafile)[path]);
                logLine("font: %s, line spacing %d, top %d, loaded in %.0f ms", path, font->lineSpacing(),
                        font->baselineToTop(), (seconds() - start) * 1000);
                return font;
            } catch (const std::exception &e) {
                logLine("font: %s: %s", path, e.what());
                return nullptr;
            }
        };
        hl1 = loadFont("fonts/HL1.font");
        hl2 = loadFont("fonts/HL2.font");
        justin = loadFont("fonts/JustinFont12Bold.font");
        if (hl2) {
            title = std::make_unique<xftl::SILFontLoader>(*hl2);
            title->scale = 2.0f;
        }
    }
    bool fonts = hl1 && hl2 && justin;

    // The game's English text and its animations, from ftl.dat; one
    // explosion's frames, drawn in a loop
    std::unique_ptr<xftl::Translator> translator;
    std::shared_ptr<xftl::AnimationSpec> explosion;
    std::optional<xftl::rendering::Image> explosionSheet;
    if (datafile) {
        try {
            double start = seconds();
            translator = std::make_unique<xftl::Translator>(*datafile, "en");
            logLine("text: %u English strings in %.0f ms; continue is \"%s\"",
                    unsigned(translator->translations().size()), (seconds() - start) * 1000,
                    (*translator)["continue"].c_str());
        } catch (const std::exception &e) {
            logLine("text: %s", e.what());
        }
        try {
            double start = seconds();
            xftl::Animations animations(*datafile);
            logLine("animations: %u animations, %u weapon animations in %.0f ms",
                    unsigned(animations.animations().size()), unsigned(animations.weaponAnimations().size()),
                    (seconds() - start) * 1000);
            explosion = animations["explosion_big2"];
            start = seconds();
            explosionSheet = datafile->readImage(resources, (*datafile)[explosion->sheet->sheetPath]);
            logLine("animation: explosion_big2, %d frames of %dx%d, %.2f s each, %s loaded in %.0f ms",
                    explosion->length, explosion->sheet->frameWidth, explosion->sheet->frameHeight, explosion->time,
                    explosion->sheet->sheetPath.c_str(), (seconds() - start) * 1000);
        } catch (const std::exception &e) {
            logLine("animations: %s", e.what());
            explosion = nullptr;
        }
    }
    const double animationStart = seconds();
    const std::string paragraph =
        "This text is wrapped by the engine's wrapString, in FTL's own font, and centred on its lines. "
        "Characters missing from the font become a question mark: \xe2\x9c\x93.";
    bool scaled = false;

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
        if ((pressed & SCE_CTRL_TRIANGLE) && menu) {
            scaled = !scaled;
            logLine("view: %s", scaled ? "scaled" : "1:1");
        }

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

        // The first frame compiles the shaders: its errors (with the
        // shader's log) go to the log, and the app leaves
        double drawStart = seconds();
        try {
            g.clear(background);
            if (menu) {
                if (scaled) {
                    // 1280x720 to 960x540: the bottom 4 rows show the background
                    g.pushTransform();
                    g.scale(float(SCREEN_W) / GAME_W, float(SCREEN_W) / GAME_W);
                    menu->draw(0, 0);
                    g.popTransform();
                } else {
                    menu->draw(0, 0);
                }
            }
            g.colour = xftl::rendering::Colour::white;
            g.fillRect(x - SQUARE / 2, y - SQUARE / 2, SQUARE, SQUARE);
            if (fonts) {
                // y is the baseline: the top of the line is baselineToTop above it
                using xftl::rendering::Colour;
                g.colour = Colour(0.0f, 0.0f, 0.0f, 0.65f);
                g.fillRect(16, 16, 560, 176);
                title->drawString(32, float(32 + 2 * title->baselineToTop()), "POCKET WORMHOLE", Colour::white);
                hl2->drawStringPaired(*hl1, 32, 84, "MISS  RESIST  -12", Colour::white, Colour(0.6f, 0.1f, 0.1f));
                justin->drawString(32, 110, std::string("Version ") + PW_VERSION + ", fonts from ftl.dat",
                                   Colour(0.8f, 0.9f, 1.0f));
                justin->drawStringCentredVertical(32, 150, 528, justin->lineSpacing(), paragraph, Colour::white);

                if (translator) {
                    g.colour = Colour(0.0f, 0.0f, 0.0f, 0.65f);
                    g.fillRect(16, 200, 560, 40);
                    const xftl::Translator &tr = *translator;
                    justin->drawString(32, 226, tr["continue"] + "  /  " + tr["intruder_alert"] + "  /  " +
                                                    tr["button_jump"] + "  /  " + tr["system_power"],
                                       Colour(1.0f, 0.85f, 0.5f));
                }

                char where[32];
                std::snprintf(where, sizeof where, "%.0f, %.0f", x, y);
                justin->drawStringCentred(x - 60, y + SQUARE / 2 + 18, 120, where, Colour::white);
            }
            if (explosion && explosionSheet && explosion->length > 0) {
                int frame = int((seconds() - animationStart) / explosion->time) % explosion->length;
                explosion->sheet->getSprite(*explosionSheet, explosion->x + frame, explosion->y).draw(620, 40);
            }
        } catch (const std::exception &e) {
            logLine("draw: %s", e.what());
            sceKernelDelayThread(5 * 1000 * 1000);
            quit(1);
        }
        double drawTime = seconds() - drawStart;
        vglSwapBuffers(GL_FALSE);
        // The first frame waits for vitaGL's splash screen to fade out (1 s)
        if (!shown) {
            logLine("first frame (drawn in %.0f ms, shaders compiled)", drawTime * 1000);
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
