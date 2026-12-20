// Port of app/src/main/java/xyz/znix/xftl/FTLFile.kt (FTLFile), whole,
// ported up to the parent's commit in UPSTREAM_PORTED.
#pragma once

#include <string>
#include <utility>

namespace xftl {

// A file of the game's data, as Datafile lists it: its path in ftl.dat
// ("data/blueprints.xml").
class FTLFile {
public:
    explicit FTLFile(std::string name) : name(std::move(name)) {}

    const std::string name;

    // Maybe tracking the source of this file (eg if it's from vanilla
    // or a mod) would be useful?
};

} // namespace xftl
