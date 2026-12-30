#include "input/connection_compiled.h"
#include "pattern/compiler.h"

#include <list>

namespace pattern {

struct LocaleStorage {
    typedef std::pair<SharedTables, const unsigned long*> Entry;
    typedef std::list<Entry> List;
    typedef std::map<unsigned long, List::iterator> Index;

    List recent;
    Index index;
};

SharedTables::SharedTables(CharacterTables* t) : tables(t), count(t) {
    EnableOwner(this, t, t);
}

SharedTables FindLocaleTables(const unsigned long& locale, unsigned max_size) {
    static LocaleStorage cache;
    typedef LocaleStorage::List List;
    typedef LocaleStorage::Index Index;
    Index::iterator found = cache.index.find(locale);
    if (found != cache.index.end()) {
        if (--cache.recent.end() != found->second) {
            // Move a hit to the back, then refresh its checked iterator.
            List entry;
            entry.splice(entry.end(), cache.recent, found->second);
            cache.recent.splice(cache.recent.end(), entry, entry.begin());
            found->second = --cache.recent.end();
        }
        return cache.recent.back().first;
    }

    SharedTables result(new CharacterTables(locale));
    cache.recent.push_back(LocaleStorage::Entry(result, NULL));
    cache.index.insert(Index::value_type(locale, --cache.recent.end()));
    cache.recent.back().second = &cache.index.find(locale)->first;

    unsigned count = cache.index.size();
    if (count > max_size) {
        List::iterator it = cache.recent.begin();
        List::iterator end = cache.recent.end();
        while (it != end && count > max_size) {
            if (it->first.count.UseCount() == 1) {
                List::iterator victim = it++;
                cache.index.erase(*victim->second);
                cache.recent.erase(victim);
                --count;
            } else {
                // The original walks back when it encounters a live owner.
                --it;
            }
        }
    }
    return result;
}

}
