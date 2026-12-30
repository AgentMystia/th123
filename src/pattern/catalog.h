#pragma once

#include "pattern/shared.h"
#include <string>

namespace pattern {

struct Catalog {
    HINSTANCE__* module;
    SharedCount count;

    Catalog() : module(NULL) {}
    Catalog(HINSTANCE__* module, void (*release)(void*));
    Catalog& operator=(const Catalog& other);
};

std::string CatalogPath();
Catalog __fastcall OpenCatalog(const std::string& name);
std::string __fastcall CatalogText(const Catalog& catalog, unsigned long locale, unsigned id,
                                   const std::string& fallback);

}
