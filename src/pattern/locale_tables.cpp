#include "pattern/compiler.h"
#include "pattern/catalog.h"

namespace pattern {

CharacterTables::SortFormat DetectSortFormat(const CharacterTables& tables, char& marker);

extern const unsigned catalog_masks[] = {
    0x104, 0x100, 0x20, 4, 0x5d7, 2, 0x5df, 0x10, 8, 1, 0x80, 0x40, 0x400, 0x800
};

}

using namespace pattern;

CharacterTables::w32_regex_traits_implementation(unsigned long id) : ByteTables(id) {
    Catalog catalog;
    std::string name = CatalogPath();
    if (!name.empty()) {
        catalog = OpenCatalog(name);
        if (!catalog.module) {
            std::string message("Unable to open message catalog: ");
            std::runtime_error error(message + name);
            RaiseRuntime(error);
        }
    }
    if (catalog.module) {
        for (int code = 0; code <= 20; ++code) {
            const char* label = DefaultMessage(code);
            std::string fallback;
            while (*label) {
                fallback.append(1, *label);
                ++label;
            }
            std::string text = CatalogText(catalog, locale, code + 200, fallback);
            std::string translated;
            for (unsigned i = 0; i < text.size(); ++i) {
                translated.append(1, text[i]);
            }
            messages[code] = translated;
        }

        static const std::string empty;
        for (unsigned i = 0; i <= 13; ++i) {
            std::string alias = CatalogText(catalog, locale, i + 300, empty);
            if (!alias.empty()) {
                aliases[alias] = catalog_masks[i];
            }
        }
    }
    sort_format = DetectSortFormat(*this, sort_marker);
}
