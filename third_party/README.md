# Third-party libraries

Kept in the repository as they come, unmodified, so the Vita build and the PC
tests build the same code. To update one, replace its files with a newer
release's and write its version here.

| Library | Version | Files | Licence | Used for |
|---|---|---|---|---|
| [pugixml](https://pugixml.org) ([GitHub](https://github.com/zeux/pugixml)) | 1.16 | `pugixml/pugixml.cpp`, `pugixml.hpp`, `pugiconfig.hpp` (from its `src/`) | MIT, `pugixml/LICENSE.md` | XML: `Datafile.parseXML`, and the engine's XML after it |
