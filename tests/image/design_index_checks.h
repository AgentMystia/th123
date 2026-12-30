#pragma once

#include "graphics/design.h"
#include "io/file.h"

#include <assert.h>

namespace design_fixture {

void Integer(CFileWriter& out, int value) {
    assert(out.Write(&value, sizeof(value)));
}

void Element(CFileWriter& out, int id, char kind) {
    Integer(out, id);
    assert(out.Write(&kind, 1));
}

void CheckIndex(const char* path) {
    const int ids[] = { 60, 20, 40, 80, 100, 90, 15, 12, 13, 1, 20, 0 };
    const int sorted[] = { 1, 12, 13, 15, 20, 40, 60, 80, 90, 100 };
    {
        CFileWriter out(path);
        assert(out.IsOpen());
        Integer(out, 1);
        Integer(out, 0);
        Integer(out, _countof(ids));
        for (unsigned i = 0; i < _countof(ids); ++i) {
            Element(out, ids[i], 1);
            Integer(out, i);
            Integer(out, ids[i]);
        }
    }
    CDesignBase layout;
    layout.Load(path);
    assert(layout.objects.size() == _countof(ids));
    assert(layout.by_id.size() == _countof(sorted));
    CDesignBase::Index::const_iterator it = layout.by_id.begin();
    for (unsigned i = 0; i < _countof(sorted); ++i, ++it) {
        assert(it != layout.by_id.end() && it->first == sorted[i]);
        assert(it->second->position.y == sorted[i] && !it->second->visible);
    }
    assert(it == layout.by_id.end());
    CDesignObjectBase* item;
    layout.Find(item, 20);
    assert(item && item->position.x == 1); // Keep the first object for a duplicate ID.
    assert(layout.objects.back()->visible && !layout.by_id.count(0));
    layout.Clear();
    assert(DeleteFileA(path));
}

} // namespace design_fixture
