// Checks src/ftldat on the PC: writes small PKG archives, good and broken,
// and reads them back. Given a real ftl.dat, also reads every file of it.
// Run it with tests/ftldat/run.sh.
#include "ftldat/ftldat.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string &what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what.c_str());
        failures++;
    }
}

void put16(std::vector<uint8_t> &b, uint32_t v) { b.push_back(v >> 8); b.push_back(v); }
void put24(std::vector<uint8_t> &b, uint32_t v) { b.push_back(v >> 16); b.push_back(v >> 8); b.push_back(v); }
void put32(std::vector<uint8_t> &b, uint32_t v) { b.push_back(v >> 24); b.push_back(v >> 16); b.push_back(v >> 8); b.push_back(v); }

struct File {
    std::string name;
    std::string data;
};

// A PKG archive of these files, laid out as FTL's
std::vector<uint8_t> archive(const std::vector<File> &files) {
    std::string names;
    std::vector<uint32_t> nameOffsets;
    for (const File &f : files) {
        nameOffsets.push_back(names.size());
        names += f.name;
        names += '\0';
    }
    uint32_t dataStart = 16 + files.size() * 20 + names.size();

    std::vector<uint8_t> b = {'P', 'K', 'G', '\n'};
    put16(b, 16);
    put16(b, 20);
    put32(b, files.size());
    put32(b, names.size());
    uint32_t offset = dataStart;
    for (size_t i = 0; i < files.size(); i++) {
        put32(b, 0x12345678); // hash: unused by the reader
        b.push_back(0);       // flags
        put24(b, nameOffsets[i]);
        put32(b, offset);
        put32(b, files[i].data.size());
        put32(b, files[i].data.size());
        offset += files[i].data.size();
    }
    b.insert(b.end(), names.begin(), names.end());
    for (const File &f : files)
        b.insert(b.end(), f.data.begin(), f.data.end());
    return b;
}

std::string write(const std::string &dir, const std::string &name, const std::vector<uint8_t> &bytes) {
    std::string path = dir + "/" + name;
    FILE *f = std::fopen(path.c_str(), "wb");
    std::fwrite(bytes.data(), 1, bytes.size(), f);
    std::fclose(f);
    return path;
}

void good(const std::string &dir) {
    std::vector<File> files = {
        {"data/blueprints.xml", "<blueprints/>"},
        {"audio/music/bp_MUS_Space.ogg", std::string(5000, 'x')},
        {"img/empty.png", ""},
        {"data/text_misc.xml", "<FTL>caf\xc3\xa9</FTL>"},
    };
    ftldat::Datafile dat;
    bool opened = dat.open(write(dir, "good.dat", archive(files)));
    check(opened, "good archive opens: " + dat.error());
    if (!opened)
        return;
    check(dat.entries().size() == files.size(), "file count");
    for (size_t i = 0; i < files.size(); i++) {
        check(dat.entries()[i].name == files[i].name, "order of " + files[i].name);
        const ftldat::Entry *e = dat.find(files[i].name);
        check(e != nullptr, "find " + files[i].name);
        std::vector<uint8_t> bytes;
        check(e && dat.read(*e, bytes) && std::string(bytes.begin(), bytes.end()) == files[i].data,
              "contents of " + files[i].name);
    }
    check(!dat.contains("data/missing.xml"), "no missing file");
    check(dat.find("data/missing.xml") == nullptr, "find missing file");
}

void bad(const std::string &dir, const std::string &name, std::vector<uint8_t> bytes, const char *expected) {
    ftldat::Datafile dat;
    bool opened = dat.open(write(dir, name, bytes));
    check(!opened, name + " refused");
    check(dat.error().find(expected) != std::string::npos,
          name + ": error \"" + dat.error() + "\" should say \"" + expected + "\"");
}

void broken(const std::string &dir) {
    std::vector<File> one = {{"data/a.xml", "abc"}};
    std::vector<uint8_t> base = archive(one);

    bad(dir, "short.dat", {'P', 'K', 'G'}, "too short");
    std::vector<uint8_t> b = base;
    b[0] = 'X';
    bad(dir, "magic.dat", b, "not a PKG");
    b = base;
    b[5] = 17;
    bad(dir, "header.dat", b, "header size");
    b = base;
    b[16 + 4] = 1;
    bad(dir, "compressed.dat", b, "compressed");
    b = base;
    b[16 + 19] = 4; // the size no longer matches the stored size
    bad(dir, "sizes.dat", b, "differ");
    b = base;
    b[16 + 7] = 200; // name offset
    bad(dir, "name.dat", b, "name outside");
    b = base;
    b[16 + 11] = 250; // data offset
    bad(dir, "data.dat", b, "past the end");
    b = base;
    b.resize(30); // cut in the entries
    bad(dir, "cut.dat", b, "past the end");
    b = base;
    b[16 + 20 + 10] = 'x'; // the name's NUL, the name table's last byte
    bad(dir, "nul.dat", b, "not terminated");

    ftldat::Datafile dat;
    check(!dat.open(dir + "/none.dat"), "missing file refused");
}

// A real ftl.dat: reads every file of it
void real(const char *path) {
    ftldat::Datafile dat;
    if (!dat.open(path)) {
        check(false, std::string(path) + ": " + dat.error());
        return;
    }
    uint64_t total = 0;
    std::vector<uint8_t> bytes;
    for (const ftldat::Entry &e : dat.entries()) {
        check(dat.read(e, bytes), "read " + e.name + ": " + dat.error());
        total += bytes.size();
    }
    check(dat.contains("data/blueprints.xml"), "ftl.dat has data/blueprints.xml");
    std::printf("%s: %zu files, %llu bytes read\n", path, dat.entries().size(), (unsigned long long)total);
}

} // namespace

int main(int argc, char **argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: ftldat_test WORKDIR [ftl.dat]\n");
        return 2;
    }
    good(argv[1]);
    broken(argv[1]);
    if (argc > 2)
        real(argv[2]);
    return failures == 0 ? 0 : 1;
}
