// Checks src/engine/Datafile on the PC: VanillaDatafile on small PKG
// archives, good and broken, and Datafile over a vanilla archive held in
// memory, and VanillaDatafile.createWithDefaultPath. Given a real ftl.dat, also reads every file of it and parses its
// XML. Run it with tests/datafile/run.sh.
#include "engine/Datafile.h"
#include "engine/sys/PlatformSpecific.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

using xftl::Datafile;
using xftl::DatafileException;
using xftl::VanillaDatafile;
using xftl::VanillaDatafileEntry;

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

std::string str(const std::vector<uint8_t> &bytes) { return std::string(bytes.begin(), bytes.end()); }

// ---- VanillaDatafile

void vanillaGood(const std::string &dir) {
    std::vector<File> files = {
        {"data/blueprints.xml", "<blueprints/>"},
        {"audio/music/bp_MUS_Space.ogg", std::string(5000, 'x')},
        {"img/empty.png", ""},
        {"data/text_misc.xml", "<FTL>caf\xc3\xa9</FTL>"},
    };
    try {
        VanillaDatafile dat(write(dir, "good.dat", archive(files)));
        check(dat.getAllFiles().size() == files.size(), "file count");
        check(dat.xmlCacheSupported(), "xmlCacheSupported");
        for (size_t i = 0; i < files.size(); i++) {
            check(dat.getAllFiles()[i].name == files[i].name, "order of " + files[i].name);
            check(dat.containsFile(files[i].name), "containsFile " + files[i].name);
            check(str(dat.read(dat[files[i].name])) == files[i].data, "contents of " + files[i].name);
        }
        check(!dat.containsFile("data/missing.xml"), "no missing file");
        check(dat.find("data/missing.xml") == nullptr, "find missing file");
        bool threw = false;
        try {
            dat["data/missing.xml"];
        } catch (const std::invalid_argument &e) {
            threw = std::string(e.what()) == "No such file 'data/missing.xml'";
        }
        check(threw, "operator[] on a missing file throws invalid_argument");
    } catch (const std::exception &e) {
        check(false, std::string("good archive: ") + e.what());
    }
}

void bad(const std::string &dir, const std::string &name, std::vector<uint8_t> bytes, const char *expected) {
    std::string error;
    try {
        VanillaDatafile dat(write(dir, name, bytes));
    } catch (const DatafileException &e) {
        error = e.what();
    }
    check(!error.empty(), name + " refused");
    check(error.find(expected) != std::string::npos,
          name + ": error \"" + error + "\" should say \"" + expected + "\"");
}

void vanillaBroken(const std::string &dir) {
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
    bad(dir, "compressed.dat", b, "does not yet support compression");
    b = base;
    b[16 + 19] = 4; // the size no longer matches the stored size
    bad(dir, "sizes.dat", b, "do not match");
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

    std::string error;
    try {
        VanillaDatafile dat(dir + "/none.dat");
    } catch (const DatafileException &e) {
        error = e.what();
    }
    check(error.find("can't open") != std::string::npos, "missing file refused: \"" + error + "\"");
}

// ---- Datafile, over an archive held in memory

class MemoryDatafile : public xftl::IVanillaDatafile {
public:
    explicit MemoryDatafile(const std::vector<File> &files) {
        for (const File &f : files) {
            entries_.push_back({f.name, uint32_t(data_.size()), uint32_t(f.data.size())});
            data_ += f.data;
        }
    }
    const std::vector<VanillaDatafileEntry> &getAllFiles() const override { return entries_; }
    bool containsFile(const std::string &name) const override {
        for (const VanillaDatafileEntry &e : entries_) {
            if (e.name == name)
                return true;
        }
        return false;
    }
    std::vector<uint8_t> read(const VanillaDatafileEntry &file) override {
        return std::vector<uint8_t>(data_.begin() + file.offset, data_.begin() + file.offset + file.length);
    }
    bool xmlCacheSupported() const override { return false; }

private:
    std::vector<VanillaDatafileEntry> entries_;
    std::string data_;
};

// createWithDefaultPath, in a base folder of its own
void defaultPath(const std::string &dir) {
    std::filesystem::path base = std::filesystem::path(dir) / "default";
    std::filesystem::create_directories(base / "ProjectWormhole");
    xftl::sys::PlatformSpecific::setBaseDir(base);

    std::string error;
    try {
        VanillaDatafile::createWithDefaultPath();
    } catch (const DatafileException &e) {
        error = e.what();
    }
    check(error == "Datafile path not set!", "no ftl-path.txt: \"" + error + "\"");

    std::string dat = write(base.string(), "ftl.dat", archive({{"data/blueprints.xml", "<FTL/>"}}));
    write((base / "ProjectWormhole").string(), "ftl-path.txt", std::vector<uint8_t>(dat.begin(), dat.end()));
    try {
        std::unique_ptr<VanillaDatafile> vanilla = VanillaDatafile::createWithDefaultPath();
        check(vanilla->getAllFiles().size() == 1 && vanilla->containsFile("data/blueprints.xml"),
              "createWithDefaultPath opens ftl-path.txt's file");
    } catch (const std::exception &e) {
        check(false, std::string("createWithDefaultPath: ") + e.what());
    }
}

void datafile() {
    auto vanilla = std::make_shared<MemoryDatafile>(std::vector<File>{
        {"data/blueprints.xml", "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<FTL>\n"
                                "  <!-- a comment -->\n"
                                "  <shipBlueprint name=\"PLAYER_SHIP_HARD\" layout=\"kestral\">\n"
                                "    <class>Kestrel Cruiser</class>\n"
                                "    <desc>  Tom &amp; Jerry &#233;  </desc>\n"
                                "  </shipBlueprint>\n"
                                "  <weaponBlueprint name=\"LASER_BURST_1\"/>\n"
                                "</FTL>\n"},
        {"data/crlf.txt", "one\r\ntwo\r\nthree\rfour\n"},
        {"data/Case.txt", "first"},
        {"data/broken.xml", "<FTL><a></FTL>"},
        {"data/case.txt", "second"},
    });
    Datafile df(vanilla);

    // checkCase: data/case.txt takes the spelling seen first, and its source
    check(df.getAllFiles().size() == 4, "four files: the two Case.txt are one");
    check(df.getOrNull("data/case.txt") == nullptr, "data/case.txt takes the first spelling");
    const xftl::FTLFile *casefile = df.getOrNull("data/Case.txt");
    check(casefile && str(df.read(*casefile)) == "second", "the later source wins, under the first spelling");
    check(df.getAllFiles()[0]->name == "data/blueprints.xml" && df.getAllFiles()[2]->name == "data/Case.txt",
          "files in the archive's order");
    check(&df.vanilla() == vanilla.get(), "vanilla()");

    bool threw = false;
    try {
        df["data/missing.xml"];
    } catch (const std::invalid_argument &e) {
        threw = std::string(e.what()) == "No such file 'data/missing.xml'";
    }
    check(threw, "Datafile[] on a missing file throws invalid_argument");

    check(df.readString(df["data/crlf.txt"]) == "one\ntwo\nthree\rfour\n", "readString turns CRLF into LF only");

    pugi::xml_document doc = df.parseXML(df["data/blueprints.xml"]);
    pugi::xml_node root = doc.document_element();
    check(std::string(root.name()) == "FTL", "root <FTL>");
    pugi::xml_node ship = root.child("shipBlueprint");
    check(std::string(ship.attribute("name").value()) == "PLAYER_SHIP_HARD", "attribute");
    check(std::string(ship.child_value("class")) == "Kestrel Cruiser", "child text");
    check(std::string(ship.child_value("desc")) == "  Tom & Jerry \xc3\xa9  ", "entities expanded, spaces kept");
    unsigned elements = 0, others = 0;
    for (pugi::xml_node n : root.children())
        (n.type() == pugi::node_element ? elements : others)++;
    check(elements == 2 && others == 0, "two elements, no comment or whitespace nodes");

    std::string error;
    try {
        df.parseXML(df["data/broken.xml"]);
    } catch (const DatafileException &e) {
        error = e.what();
    }
    check(error.rfind("FTL:data/broken.xml: ", 0) == 0, "parse error names the file: \"" + error + "\"");
}

// ---- A real ftl.dat

void real(const char *path) {
    using clock = std::chrono::steady_clock;
    try {
        auto vanilla = std::make_shared<VanillaDatafile>(path);
        Datafile df(vanilla);
        uint64_t total = 0;
        for (const xftl::FTLFile *file : df.getAllFiles())
            total += df.read(*file).size();

        unsigned xml = 0;
        auto start = clock::now();
        for (const xftl::FTLFile *file : df.getAllFiles()) {
            if (file->name.size() > 4 && file->name.compare(file->name.size() - 4, 4, ".xml") == 0) {
                df.parseXML(*file);
                xml++;
            }
        }
        double ms = std::chrono::duration<double, std::milli>(clock::now() - start).count();
        check(df.getOrNull("data/blueprints.xml") != nullptr, "ftl.dat has data/blueprints.xml");
        std::printf("%s: %zu files, %llu bytes read; %u XML files parsed in %.0f ms\n", path, df.getAllFiles().size(),
                    (unsigned long long)total, xml, ms);
    } catch (const std::exception &e) {
        check(false, std::string(path) + ": " + e.what());
    }
}

} // namespace

int main(int argc, char **argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: datafile_test WORKDIR [ftl.dat]\n");
        return 2;
    }
    vanillaGood(argv[1]);
    vanillaBroken(argv[1]);
    datafile();
    defaultPath(argv[1]);
    if (argc > 2)
        real(argv[2]);
    return failures == 0 ? 0 : 1;
}
