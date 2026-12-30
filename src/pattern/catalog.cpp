#include "pattern/catalog.h"
#include "pattern/stack_pool.h"
#include "input/connection_compiled.h"

#include <windows.h>

namespace pattern {

volatile long catalog_lock;

std::string& CatalogStorage() {
    static std::string path;
    return path;
}

std::string CatalogPath() {
    StackLock guard(catalog_lock, true);
    std::string path = CatalogStorage();
    return path;
}

Catalog::Catalog(HMODULE handle, void (*release)(void*))
    : module(handle), count(handle, release) {
    EnableOwner(this, handle, handle);
}

Catalog& Catalog::operator=(const Catalog& other) {
    Catalog copy(other);
    std::swap(module, copy.module);
    std::swap(count.block, copy.count.block);
    return *this;
}

void ReleaseCatalog(void* module) {
    FreeLibrary(static_cast<HMODULE>(module));
}

Catalog __fastcall OpenCatalog(const std::string& name) {
    return Catalog(LoadLibraryA(name.c_str()), ReleaseCatalog);
}

std::string __fastcall CatalogText(const Catalog& catalog, unsigned long locale, unsigned id,
                                   const std::string& fallback) {
    char text[256];
    HMODULE module = catalog.module;
    if (!LoadStringA(module, id, text, sizeof text)) {
        return fallback;
    }
    return text;
}

}
