// Test PKG archives (ftl.dat's format), written into memory.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace testpkg {

inline void put16(std::vector<uint8_t> &b, uint32_t v) { b.push_back(v >> 8); b.push_back(v); }
inline void put24(std::vector<uint8_t> &b, uint32_t v) { b.push_back(v >> 16); b.push_back(v >> 8); b.push_back(v); }
inline void put32(std::vector<uint8_t> &b, uint32_t v) { b.push_back(v >> 24); b.push_back(v >> 16); b.push_back(v >> 8); b.push_back(v); }

struct File {
    std::string name;
    std::string data;
};

// A PKG archive of these files, laid out as FTL's
inline std::vector<uint8_t> archive(const std::vector<File> &files) {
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

} // namespace testpkg
