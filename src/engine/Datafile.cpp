#include "engine/Datafile.h"

#include <cerrno>
#include <cstring>
#include <filesystem>
#include <optional>

#include <fcntl.h>
#include <unistd.h>

#include "engine/game/MainGame.h"
#include "engine/rendering/TextureLoader.h"

namespace xftl {

namespace {

constexpr uint32_t HEADER_SIZE = 16;
constexpr uint32_t ENTRY_SIZE = 20;

uint32_t be16(const uint8_t *p) { return (uint32_t(p[0]) << 8) | p[1]; }
uint32_t be24(const uint8_t *p) { return (uint32_t(p[0]) << 16) | (uint32_t(p[1]) << 8) | p[2]; }
uint32_t be32(const uint8_t *p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }

// Plain read(), not the C library's fread(): on the Vita, fread() splits a
// big read into small ones, which read 2.6 MB/s from the card (measured on
// 2026-12-20, docs/TODO.md); read() goes straight to sceIoRead.
bool readFully(int fd, void *dst, size_t size) {
    uint8_t *p = static_cast<uint8_t *>(dst);
    while (size > 0) {
        ssize_t n = ::read(fd, p, size);
        if (n <= 0) {
            if (n < 0 && errno == EINTR)
                continue;
            return false;
        }
        p += n;
        size -= size_t(n);
    }
    return true;
}

[[noreturn]] void fail(const std::string &why) { throw DatafileException(why); }

} // namespace

// ---- VanillaDatafile

VanillaDatafile::VanillaDatafile(const std::string &underlyingFile) {
    fi_ = ::open(underlyingFile.c_str(), O_RDONLY);
    if (fi_ < 0)
        fail("can't open " + underlyingFile + ": " + std::strerror(errno));

    // The checks below would throw from the constructor, which then never
    // runs the destructor: close the file on the way out
    try {
        // The file's size, to check that every entry lies inside it (the
        // files are under 2 GB: FTL's is about 280 MB)
        off_t size = ::lseek(fi_, 0, SEEK_END);
        if (size < 0 || ::lseek(fi_, 0, SEEK_SET) != 0)
            fail("can't get the size of " + underlyingFile);
        fileSize_ = uint64_t(size);

        uint8_t header[HEADER_SIZE];
        if (!readFully(fi_, header, sizeof header))
            fail("too short for its header");
        // The 'PKG\n' header
        if (std::memcmp(header, "PKG\n", 4) != 0)
            fail("not a PKG archive (FTL 1.6 or later)");
        if (be16(header + 4) != HEADER_SIZE)
            fail("header size " + std::to_string(be16(header + 4)) + ", not 16");
        if (be16(header + 6) != ENTRY_SIZE)
            fail("entry size " + std::to_string(be16(header + 6)) + ", not 20");
        uint32_t fileCount = be32(header + 8);
        uint32_t nameSize = be32(header + 12);

        if (HEADER_SIZE + uint64_t(fileCount) * ENTRY_SIZE + nameSize > fileSize_)
            fail("its entries and names go past the end of the file");

        // We used to read the data directly out of the stream, but this
        // caused lots and lots of syscalls, which wasn't great from a
        // performance standpoint.
        std::vector<uint8_t> entryData(size_t(fileCount) * ENTRY_SIZE);
        std::vector<uint8_t> nameData(nameSize);
        if (!readFully(fi_, entryData.data(), entryData.size()) || !readFully(fi_, nameData.data(), nameData.size()))
            fail("short read in the entries or names");

        entries_.reserve(fileCount);
        index_.reserve(fileCount);
        for (uint32_t i = 0; i < fileCount; i++) {
            const uint8_t *e = entryData.data() + size_t(i) * ENTRY_SIZE;
            // e[0..3]: the file name hash
            uint8_t flags = e[4];
            uint32_t nameOffset = be24(e + 5);
            uint32_t offset = be32(e + 8);
            uint32_t compressedSize = be32(e + 12);
            uint32_t decompressedSize = be32(e + 16);

            std::string where = "entry " + std::to_string(i);
            if (flags != 0)
                fail(where + ": Datafile does not yet support compression (flags " + std::to_string(flags) + ")");
            if (compressedSize != decompressedSize)
                fail(where + ": Compressed and uncompressed file sizes do not match");
            // The Kotlin version leaves these to the buffers' exceptions
            if (nameOffset >= nameSize)
                fail(where + ": name outside the name table");
            const void *end = std::memchr(nameData.data() + nameOffset, 0, nameSize - nameOffset);
            if (!end)
                fail(where + ": name not terminated");
            if (uint64_t(offset) + decompressedSize > fileSize_)
                fail(where + ": data goes past the end of the file");

            Entry entry;
            entry.name.assign(reinterpret_cast<const char *>(nameData.data() + nameOffset),
                              static_cast<const uint8_t *>(end) - (nameData.data() + nameOffset));
            entry.offset = offset;
            entry.length = decompressedSize;

            // A name twice: the later one wins, as in the Kotlin HashMap
            auto it = index_.find(entry.name);
            if (it != index_.end()) {
                entries_[it->second] = entry;
            } else {
                index_.emplace(entry.name, entries_.size());
                entries_.push_back(std::move(entry));
            }
        }
    } catch (...) {
        ::close(fi_);
        fi_ = -1;
        throw;
    }
}

VanillaDatafile::~VanillaDatafile() {
    if (fi_ >= 0)
        ::close(fi_);
}

std::unique_ptr<VanillaDatafile> VanillaDatafile::createWithDefaultPath() {
    std::optional<std::filesystem::path> path = game::MainGame::findFtlDat();
    if (!path)
        fail("Datafile path not set!");
    return std::make_unique<VanillaDatafile>(path->string());
}

const VanillaDatafile::Entry &VanillaDatafile::operator[](const std::string &name) const {
    const Entry *entry = find(name);
    if (!entry)
        throw std::invalid_argument("No such file '" + name + "'");
    return *entry;
}

const VanillaDatafile::Entry *VanillaDatafile::find(const std::string &name) const {
    auto it = index_.find(name);
    return it == index_.end() ? nullptr : &entries_[it->second];
}

std::vector<uint8_t> VanillaDatafile::read(const Entry &file) {
    std::vector<uint8_t> bytes(file.length);
    // (the Kotlin version reads once, and may fall short silently)
    if (::lseek(fi_, off_t(file.offset), SEEK_SET) != off_t(file.offset) || !readFully(fi_, bytes.data(), bytes.size()))
        fail("short read in " + file.name);
    return bytes;
}

// ---- Datafile

Datafile::Datafile(std::shared_ptr<IVanillaDatafile> vanilla) : vanilla_(std::move(vanilla)) {
    // SlipstreamPatcher's init: register all the files from vanilla. A name
    // differing only by case from one seen before takes that one's
    // spelling, and replaces its source.
    fileList_.reserve(vanilla_->getAllFiles().size());
    for (const VanillaDatafileEntry &file : vanilla_->getAllFiles()) {
        std::string name = checkCase(file.name);
        if (sources_.insert_or_assign(name, &file).second) {
            // Datafile.files: one FTLFile per name the patcher holds
            files_.emplace(name, fileList_.size());
            fileList_.emplace_back(name);
        }
    }

    // patcher.patch(slipstreamMods): no mods yet
}

std::string Datafile::checkCase(const std::string &innerPath) {
    // Files should be case-insensitive (using the English locale, since
    // that's what almost all mods will be tested against): the paths are
    // ASCII, so lower-casing them byte by byte is enough.
    std::string lower = innerPath;
    for (char &c : lower) {
        if (c >= 'A' && c <= 'Z')
            c = char(c - 'A' + 'a');
    }

    // Use the original case, if we're replacing a file. (The Kotlin version
    // warns when a mod's case doesn't match: no mods yet.)
    auto it = toOriginalCase_.find(lower);
    if (it != toOriginalCase_.end())
        return it->second;

    // If we haven't seen this filename before, register it
    toOriginalCase_.emplace(lower, innerPath);
    return innerPath;
}

const FTLFile &Datafile::operator[](const std::string &name) const {
    const FTLFile *file = getOrNull(name);
    if (!file)
        throw std::invalid_argument("No such file '" + name + "'");
    return *file;
}

const FTLFile *Datafile::getOrNull(const std::string &name) const {
    auto it = files_.find(name);
    return it == files_.end() ? nullptr : &fileList_[it->second];
}

std::vector<uint8_t> Datafile::read(const FTLFile &file) {
    return vanilla_->read(*sources_.at(file.name));
}

rendering::Image Datafile::readImage(sys::ResourceContext &context, const FTLFile &file) {
    return rendering::TextureLoader::loadImage(context, read(file), file.name);
}

std::string Datafile::readString(const FTLFile &file) {
    std::vector<uint8_t> bytes = read(file);
    // The vanilla files use LF endings, but mods might introduce CRLF endings too.
    std::string text;
    text.reserve(bytes.size());
    for (size_t i = 0; i < bytes.size(); i++) {
        if (bytes[i] == '\r' && i + 1 < bytes.size() && bytes[i + 1] == '\n')
            continue;
        text.push_back(char(bytes[i]));
    }
    return text;
}

pugi::xml_document Datafile::parseXML(const FTLFile &file) {
    // The Kotlin version caches files patched by mods (PatchedXMLCache):
    // vanilla files aren't cached, they're quick to parse.
    std::vector<uint8_t> bytes = read(file);
    pugi::xml_document document;
    pugi::xml_parse_result result = document.load_buffer(bytes.data(), bytes.size());
    if (!result)
        throw DatafileException("FTL:" + file.name + ": " + result.description() + " at offset " +
                                std::to_string(result.offset));
    return document;
}

std::vector<const FTLFile *> Datafile::getAllFiles() const {
    std::vector<const FTLFile *> all;
    all.reserve(fileList_.size());
    for (const FTLFile &file : fileList_)
        all.push_back(&file);
    return all;
}

} // namespace xftl
