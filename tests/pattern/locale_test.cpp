#include "pattern/catalog.h"
#include "pattern/compiler.h"
#include "pattern/owner.h"
#include "pattern/stack_pool.h"

#include <windows.h>
#include <assert.h>

using namespace pattern;

static unsigned releases;
static int fixture;

static void ReleaseFixture(void* handle) {
    assert(handle == &fixture);
    ++releases;
}

static void CheckCatalog() {
    assert(CatalogPath().empty());
    Catalog copy;
    assert(!copy.count.UseCount());
    {
        Catalog catalog(reinterpret_cast<HMODULE>(&fixture), ReleaseFixture);
        copy = catalog;
        assert(copy.module == catalog.module && copy.count.UseCount() == 2);
        typedef void (*Release)(void*);
        void* deleter = copy.count.block->Deleter(typeid(Release));
        assert(deleter && *static_cast<Release*>(deleter) == ReleaseFixture);
        assert(!copy.count.block->Deleter(typeid(int)));
        copy = copy;
        assert(copy.count.UseCount() == 2);
    }
    assert(copy.count.UseCount() == 1 && !releases);
    copy = Catalog();
    assert(releases == 1);
    assert(CatalogText(copy, 0x409, 65535, "missing") == "missing");
}

static void CheckTables(const CharacterTables& tables) {
    assert(tables.locale == 0x409);
    assert(tables.syntax['('] == 1 && tables.syntax[')'] == 2);
    assert(tables.syntax['0'] == 17 && tables.syntax['9'] == 17);
    assert(tables.syntax['b'] == 18 && tables.syntax['A'] == 24);
    assert(tables.syntax['q'] == 22 && tables.syntax['U'] == 23);
    assert(tables.lower['A'] == 'a' && tables.lower['0'] == '0');
    assert(tables.classes['A'] & C1_UPPER);
    assert(tables.classes['0'] & C1_DIGIT);
    assert(tables.messages.empty() && tables.aliases.empty());
    assert(tables.sort_format >= CharacterTables::kSimple &&
           tables.sort_format <= CharacterTables::kUnknown);
}

// Pin only the control block while observing eviction. A strong reference
// would keep the entry in use.
static ControlBlock* Observe(unsigned long locale) {
    SharedTables tables = LocaleTables(locale);
    _InterlockedIncrement(&tables.count.block->weak_references);
    return tables.count.block;
}

static void ReleaseObservation(ControlBlock* block) {
    if (!_InterlockedDecrement(&block->weak_references)) {
        block->Destroy();
    }
}

static void CheckCache() {
    ControlBlock* first = Observe(0x409);
    ControlBlock* second = Observe(0x411);
    LocaleTables(0x40c);
    LocaleTables(0x407);
    LocaleTables(0x410);

    {
        SharedTables hit = LocaleTables(0x409);
        assert(hit.count.block == first && hit.count.UseCount() == 2);
        typedef boost::detail::sp_counted_impl_p<CharacterTables> TableOwner;
        TableOwner* owner = dynamic_cast<TableOwner*>(hit.count.block);
        assert(owner && owner->object == hit.tables);
        CheckTables(*hit.tables);
        Traits another(0x409);
        assert(another.tables == hit.tables && hit.count.UseCount() == 3);
    }
    assert(first->references == 1 && second->references == 1);
    LocaleTables(0xc0a);
    assert(first->references == 1 && !second->references);
    ReleaseObservation(second);
    ReleaseObservation(first);
}

int main() {
    volatile long lock = 0;
    {
        StackLock guard(lock, false);
        assert(!guard);
        guard.Acquire();
        assert(guard && lock);
    }
    assert(!lock);
    CheckCatalog();
    CheckCache();
    return 0;
}
