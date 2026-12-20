#include "ftldat/ftldat.h"

#include <cerrno>
#include <cstring>

namespace ftldat {

namespace {

constexpr uint32_t HEADER_SIZE = 16;
constexpr uint32_t ENTRY_SIZE = 20;

uint32_t be16(const uint8_t *p) { return (uint32_t(p[0]) << 8) | p[1]; }
uint32_t be24(const uint8_t *p) { return (uint32_t(p[0]) << 16) | (uint32_t(p[1]) << 8) | p[2]; }
uint32_t be32(const uint8_t *p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }

bool readFully(FILE *f, void *dst, size_t size) { return std::fread(dst, 1, size, f) == size; }

} // namespace

Datafile::~Datafile() {
    if (file_)
        std::fclose(file_);
}

bool Datafile::fail(const std::string &why) {
    error_ = why;
    return false;
}

bool Datafile::open(const std::string &path) {
    if (file_) {
        std::fclose(file_);
        file_ = nullptr;
    }
    entries_.clear();
    index_.clear();
    error_.clear();

    file_ = std::fopen(path.c_str(), "rb");
    if (!file_)
        return fail("can't open " + path + ": " + std::strerror(errno));

    // The file's size, to check that every entry lies inside it (the files
    // are under 4 GB: FTL's is about 280 MB)
    if (std::fseek(file_, 0, SEEK_END) != 0)
        return fail("can't seek in " + path);
    long size = std::ftell(file_);
    if (size < 0 || std::fseek(file_, 0, SEEK_SET) != 0)
        return fail("can't get the size of " + path);
    fileSize_ = uint64_t(size);

    uint8_t header[HEADER_SIZE];
    if (!readFully(file_, header, sizeof header))
        return fail("too short for its header");
    if (std::memcmp(header, "PKG\n", 4) != 0)
        return fail("not a PKG archive (FTL 1.6 or later)");
    if (be16(header + 4) != HEADER_SIZE)
        return fail("header size " + std::to_string(be16(header + 4)) + ", not 16");
    if (be16(header + 6) != ENTRY_SIZE)
        return fail("entry size " + std::to_string(be16(header + 6)) + ", not 20");
    uint32_t fileCount = be32(header + 8);
    uint32_t nameSize = be32(header + 12);

    if (HEADER_SIZE + uint64_t(fileCount) * ENTRY_SIZE + nameSize > fileSize_)
        return fail("its entries and names go past the end of the file");

    // Read in two blocks rather than entry by entry (many small reads are
    // slow, on the Vita's card as on Android)
    std::vector<uint8_t> entryData(size_t(fileCount) * ENTRY_SIZE);
    std::vector<uint8_t> nameData(nameSize);
    if (!readFully(file_, entryData.data(), entryData.size()) || !readFully(file_, nameData.data(), nameData.size()))
        return fail("short read in the entries or names");

    entries_.reserve(fileCount);
    index_.reserve(fileCount);
    for (uint32_t i = 0; i < fileCount; i++) {
        const uint8_t *e = entryData.data() + size_t(i) * ENTRY_SIZE;
        // e[0..3]: the name's hash, unused
        uint8_t flags = e[4];
        uint32_t nameOffset = be24(e + 5);
        uint32_t offset = be32(e + 8);
        uint32_t storedSize = be32(e + 12);
        uint32_t length = be32(e + 16);

        std::string where = "entry " + std::to_string(i);
        if (flags != 0)
            return fail(where + ": compressed (flags " + std::to_string(flags) + "), not supported");
        if (storedSize != length)
            return fail(where + ": stored and real sizes differ");
        if (nameOffset >= nameSize)
            return fail(where + ": name outside the name table");
        const void *end = std::memchr(nameData.data() + nameOffset, 0, nameSize - nameOffset);
        if (!end)
            return fail(where + ": name not terminated");
        if (uint64_t(offset) + length > fileSize_)
            return fail(where + ": data goes past the end of the file");

        Entry entry;
        entry.name.assign(reinterpret_cast<const char *>(nameData.data() + nameOffset),
                          static_cast<const uint8_t *>(end) - (nameData.data() + nameOffset));
        entry.offset = offset;
        entry.length = length;

        // A name twice: the later one wins, as in the Kotlin HashMap
        auto it = index_.find(entry.name);
        if (it != index_.end()) {
            entries_[it->second] = entry;
        } else {
            index_.emplace(entry.name, entries_.size());
            entries_.push_back(std::move(entry));
        }
    }
    return true;
}

const Entry *Datafile::find(const std::string &name) const {
    auto it = index_.find(name);
    return it == index_.end() ? nullptr : &entries_[it->second];
}

bool Datafile::read(const Entry &entry, std::vector<uint8_t> &out) {
    out.resize(entry.length);
    if (!file_)
        return fail("not open");
    if (std::fseek(file_, long(entry.offset), SEEK_SET) != 0 || !readFully(file_, out.data(), out.size()))
        return fail("short read in " + entry.name);
    return true;
}

} // namespace ftldat
