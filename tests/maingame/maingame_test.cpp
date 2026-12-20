// Checks MainGame::findFtlDat (src/engine/game/MainGame.cpp): see run.sh.
#include "engine/game/MainGame.h"
#include "engine/sys/PlatformSpecific.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

#include <sys/stat.h>
#include <unistd.h>

namespace fs = std::filesystem;
using xftl::game::MainGame;
using xftl::sys::PlatformSpecific;

namespace {

int failures = 0;

void check(bool ok, const std::string &what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what.c_str());
        failures++;
    }
}

void write(const fs::path &path, const std::string &text) {
    std::ofstream(path, std::ios::binary) << text;
}

std::string read(const fs::path &path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

// findFtlDat's result, or "none", or "threw"
std::string find() {
    try {
        std::optional<fs::path> path = MainGame::findFtlDat();
        return path ? path->string() : "none";
    } catch (const std::runtime_error &) {
        return "threw";
    }
}

void expect(const std::string &got, const std::string &want, const std::string &what) {
    check(got == want, what + ": got \"" + got + "\", want \"" + want + "\"");
}

} // namespace

int main(int argc, char **argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: maingame_test WORKDIR\n");
        return 2;
    }
    const fs::path base = argv[1];
    fs::create_directories(base);
    PlatformSpecific::setBaseDir(base);
    const fs::path saves = PlatformSpecific::INSTANCE().saveGamePath();
    const fs::path pathFile = PlatformSpecific::INSTANCE().ftlDatPathFile();
    const fs::path dat = base / "ftl.dat";
    write(dat, "PKG\n");

    // No save folder: the placeholder can't be written
    expect(find(), "none", "no save folder");
    check(!fs::exists(saves), "no save folder created");

    // A save folder but no ftl-path.txt: the placeholder is written
    fs::create_directories(saves);
    expect(find(), "none", "no ftl-path.txt");
    expect(read(pathFile), "Put the path to ftl.dat here", "placeholder");
    expect(find(), "none", "the placeholder");

    // A path to a file, with whitespace around it as String.strip() removes
    write(pathFile, dat.string());
    expect(find(), dat.string(), "path");
    write(pathFile, " \t" + dat.string() + "\r\n\n");
    expect(find(), dat.string(), "path with ASCII whitespace");
    write(pathFile, "\xe3\x80\x80" + dat.string() + "\xe2\x80\x83\x1f");
    expect(find(), dat.string(), "path with U+3000, U+2003 and U+001F");
    write(pathFile, "\xc2\xa0" + dat.string());
    expect(find(), "none", "U+00A0 isn't stripped");

    // A path to nothing, to a folder, with a NUL
    write(pathFile, (base / "missing.dat").string());
    expect(find(), "none", "path to nothing");
    write(pathFile, base.string());
    expect(find(), "none", "path to a folder");
    write(pathFile, dat.string() + std::string("\0x", 2));
    expect(find(), "none", "path with a NUL");
    write(pathFile, "");
    expect(find(), "none", "empty ftl-path.txt");

    // ftl-path.txt as a folder: not a file, and the placeholder can't go there
    fs::remove(pathFile);
    fs::create_directory(pathFile);
    expect(find(), "none", "ftl-path.txt is a folder");
    fs::remove(pathFile);

    // An ftl-path.txt that can't be read: it throws (unless root reads it)
    write(pathFile, dat.string());
    chmod(pathFile.c_str(), 0);
    if (geteuid() != 0)
        expect(find(), "threw", "unreadable ftl-path.txt");
    chmod(pathFile.c_str(), 0644);

    // XFTL_DATAFILE wins, and isn't checked
    setenv("XFTL_DATAFILE", "/nowhere/ftl.dat", 1);
    expect(find(), "/nowhere/ftl.dat", "XFTL_DATAFILE");
    unsetenv("XFTL_DATAFILE");
    expect(find(), dat.string(), "without XFTL_DATAFILE again");

    return failures ? 1 : 0;
}
