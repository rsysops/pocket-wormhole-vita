// Reads FTL's ftl.dat: the "PKG" archive of the game's data.
//
// Port of VanillaDatafile (app/src/main/java/xyz/znix/xftl/Datafile.kt),
// ported up to the parent's commit in UPSTREAM_PORTED. Portable C++17: it
// builds for the Vita and on the PC (tests/ftldat).
//
// The format, all numbers big-endian:
//   header (16 bytes): "PKG\n", u16 header size (16), u16 entry size (20),
//                      u32 file count, u32 size of the name table
//   entries (20 bytes each): u32 name hash, u8 flags (0: stored, the only
//                      kind FTL uses), u24 name offset in the name table,
//                      u32 data offset, u32 stored size, u32 size
//   name table: NUL-terminated UTF-8 paths ("data/blueprints.xml")
//   the files' data, uncompressed
#pragma once

#include <cstdint>
#include <cstdio>
#include <string>
#include <unordered_map>
#include <vector>

namespace ftldat {

struct Entry {
    std::string name;
    uint32_t offset = 0;
    uint32_t length = 0;
};

class Datafile {
public:
    Datafile() = default;
    ~Datafile();
    Datafile(const Datafile &) = delete;
    Datafile &operator=(const Datafile &) = delete;

    // Opens and indexes the file. On failure returns false, and error() says
    // why (the Kotlin version throws there).
    bool open(const std::string &path);
    const std::string &error() const { return error_; }

    // In the archive's order.
    const std::vector<Entry> &entries() const { return entries_; }
    bool contains(const std::string &name) const { return index_.count(name) != 0; }
    // nullptr if there's no such file
    const Entry *find(const std::string &name) const;

    // Reads a file's bytes; false (and error()) if the read falls short.
    bool read(const Entry &entry, std::vector<uint8_t> &out);

private:
    bool fail(const std::string &why);

    FILE *file_ = nullptr;
    uint64_t fileSize_ = 0;
    std::vector<Entry> entries_;
    std::unordered_map<std::string, size_t> index_;
    std::string error_;
};

} // namespace ftldat
