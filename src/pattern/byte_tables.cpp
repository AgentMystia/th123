#include "pattern/compiler.h"
#include "pattern/catalog.h"

#include <windows.h>

namespace pattern {

const char* __fastcall SyntaxLabel(unsigned char syntax);

static bool HasType(unsigned long locale, char ch, unsigned type) {
    WORD classification;
    return GetStringTypeExA(locale, CT_CTYPE1, &ch, 1, &classification) &&
        (classification & type) != 0;
}

void ByteTables::Initialize() {
    memset(syntax, 0, sizeof syntax);
    Catalog catalog;
    std::string name = CatalogPath();
    if (!name.empty()) {
        catalog = OpenCatalog(name);
        if (!catalog.module) {
            std::string message("Unable to open message catalog: ");
            std::runtime_error error(message + name);
            RaiseRuntime(error);
        } else {
            for (unsigned char token = 1; token < 60; ++token) {
                std::string text = CatalogText(catalog, locale, token, SyntaxLabel(token));
                for (unsigned i = 0; i < text.size(); ++i) {
                    syntax[static_cast<unsigned char>(text[i])] = token;
                }
            }
            goto classify;
        }
    }

    for (unsigned char token = 1; token < 60; ++token) {
        const char* label = SyntaxLabel(token);
        while (label && *label) {
            syntax[static_cast<unsigned char>(*label)] = token;
            ++label;
        }
    }

classify:
    // Fill otherwise unassigned letter escapes from the active locale.
    unsigned char ch = 'A';
    do {
        if (!syntax[ch]) {
            if (HasType(locale, ch, C1_LOWER)) {
                syntax[ch] = 22;
            } else if (HasType(locale, ch, C1_UPPER)) {
                syntax[ch] = 23;
            }
        }
    } while (ch++ != 255);

    char input[256];
    for (int i = 0; i < 256; ++i) {
        input[i] = static_cast<char>(i);
    }
    int mapped = LCMapStringA(locale, LCMAP_LOWERCASE, input, 256, lower, 256);
    for (; mapped < 256; ++mapped) {
        lower[mapped] = static_cast<char>(mapped);
    }
    GetStringTypeExA(locale, CT_CTYPE1, input, 256, classes);
}

}
