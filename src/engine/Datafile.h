// Port of app/src/main/java/xyz/znix/xftl/Datafile.kt (IVanillaDatafile,
// VanillaDatafile, Datafile), ported up to the parent's commit in
// UPSTREAM_PORTED.
//
// Not ported yet (docs/TODO.md):
// - mods: Datafile's slipstreamMods, which SlipstreamPatcher applies and
//   PatchedXMLCache caches, and Datafile.loadWithMods, which reads them from
//   the mods folder. Without mods, Datafile serves the vanilla files.
// - Datafile.open: an InputStream over read()'s bytes. Callers use read().
//
// FTL's ftl.dat is a "PKG" archive, all numbers big-endian:
//   header (16 bytes): "PKG\n", u16 header size (16), u16 entry size (20),
//                      u32 file count, u32 size of the name table
//   entries (20 bytes each): u32 name hash, u8 flags (0: stored, the only
//                      kind FTL uses), u24 name offset in the name table,
//                      u32 data offset, u32 stored size, u32 size
//   name table: NUL-terminated UTF-8 paths ("data/blueprints.xml")
//   the files' data, uncompressed
#pragma once

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "engine/FTLFile.h"
#include "engine/rendering/Image.h"
#include "engine/sys/ResourceContext.h"
#include "pugixml.hpp"

namespace xftl {

// What the Kotlin version's check() and error() throw while reading
// ftl.dat, and what a parse error in parseXML() throws.
class DatafileException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// VanillaDatafile.Entry in Kotlin (declared here: IVanillaDatafile needs it)
struct VanillaDatafileEntry {
    std::string name;
    uint32_t offset = 0;
    uint32_t length = 0;
};

/**
 * Represents a vanilla FTL .dat file, without any mods applied.
 *
 * This is an interface, so tests can run without the vanilla assets.
 *
 * [Datafile] acts as a layer over the top of this, applying changes from
 * [SlipstreamPatcher] and any other mod sources we might later have.
 */
class IVanillaDatafile {
public:
    virtual ~IVanillaDatafile() = default;

    virtual const std::vector<VanillaDatafileEntry> &getAllFiles() const = 0;
    virtual bool containsFile(const std::string &name) const = 0;
    virtual std::vector<uint8_t> read(const VanillaDatafileEntry &file) = 0;

    /**
     * True if patched files can be stored in the XML cache.
     *
     * This is notably false for automated tests.
     */
    virtual bool xmlCacheSupported() const = 0;
};

class VanillaDatafile : public IVanillaDatafile {
public:
    using Entry = VanillaDatafileEntry;

    // Opens and indexes the file; throws DatafileException if it can't.
    explicit VanillaDatafile(const std::string &underlyingFile);
    ~VanillaDatafile() override;

    // Opens the ftl.dat that MainGame::findFtlDat() finds; throws
    // DatafileException if it finds none, or if the file can't be read.
    static std::unique_ptr<VanillaDatafile> createWithDefaultPath();

    VanillaDatafile(const VanillaDatafile &) = delete;
    VanillaDatafile &operator=(const VanillaDatafile &) = delete;

    bool xmlCacheSupported() const override { return true; }

    // Kotlin's get(name): throws std::invalid_argument for a missing file.
    const Entry &operator[](const std::string &name) const;
    // nullptr for a missing file (in Kotlin, files[name])
    const Entry *find(const std::string &name) const;

    bool containsFile(const std::string &name) const override { return index_.count(name) != 0; }

    // Throws DatafileException if the read falls short.
    std::vector<uint8_t> read(const Entry &file) override;

    // In the archive's order (the Kotlin version's is a HashMap's).
    const std::vector<Entry> &getAllFiles() const override { return entries_; }

private:
    int fi_ = -1; // the file's descriptor (Kotlin: a RandomAccessFile)
    uint64_t fileSize_ = 0;
    std::vector<Entry> entries_;
    std::unordered_map<std::string, size_t> index_;
};

class Datafile {
public:
    // Kotlin: Datafile(vanilla, slipstreamMods). Mods aren't ported yet: this
    // is the Kotlin version with an empty list of mods.
    explicit Datafile(std::shared_ptr<IVanillaDatafile> vanilla);
    virtual ~Datafile() = default;

    IVanillaDatafile &vanilla() const { return *vanilla_; }

    // Kotlin's get(name): throws std::invalid_argument for a missing file.
    const FTLFile &operator[](const std::string &name) const;
    const FTLFile *getOrNull(const std::string &name) const;

    std::vector<uint8_t> read(const FTLFile &file);

    // The file as UTF-8 text, with CRLF line endings turned into LF.
    std::string readString(const FTLFile &file);

    // Decodes the file and makes a texture of it (registered in [context]):
    // needs a GL context. Throws std::runtime_error if it can't be decoded.
    virtual rendering::Image readImage(sys::ResourceContext &context, const FTLFile &file);

    // Throws DatafileException on a parse error. Parsed with pugixml's
    // default options: character references and the five predefined
    // entities are expanded (as JDOM does), comments are dropped, and so are
    // text nodes of whitespace only. Read text with text() and trim it
    // where the Kotlin code calls getTextTrim().
    pugi::xml_document parseXML(const FTLFile &file);

    // In the archive's order (the Kotlin version's is a HashMap's).
    std::vector<const FTLFile *> getAllFiles() const;

private:
    // SlipstreamPatcher.checkCase: the first spelling seen of a path,
    // whatever its case
    std::string checkCase(const std::string &innerPath);

    std::shared_ptr<IVanillaDatafile> vanilla_;
    // SlipstreamPatcher.files: each name's source (only vanilla files, for
    // now), and its toOriginalCase
    std::unordered_map<std::string, const VanillaDatafileEntry *> sources_;
    std::unordered_map<std::string, std::string> toOriginalCase_;
    // Datafile.files, kept in the archive's order
    std::vector<FTLFile> fileList_;
    std::unordered_map<std::string, size_t> files_;
};

} // namespace xftl
