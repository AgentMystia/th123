#pragma once

#include "graphics/design_elements.h"
#include "graphics/design_lookup.h"

#include <assert.h>
#include <string.h>

// Supply the same result layout to the standalone animation and the scenario.
// Elements, lookup and ownership follow the real CDesignBase interface.
namespace {

int panels;
int clears;

template<class T>
void AddElement(CDesignBase& design, int id) {
    T* item = new T;
    item->position.x = float(id * 2);
    item->position.y = float(id);
    item->visible = false;
    design.by_id[id] = item;
    design.objects.push_back(item);
}

} // namespace

void CDesignBase::Load(const char* path) {
    assert(!strcmp(path, "data/infoeffect/result/result.dat"));
    for (int id = 3; id <= 6; ++id)
        AddElement<CDesignSprite>(*this, id);
    for (int row = 1; row <= 3; ++row)
        AddElement<CDesignObjectBase>(*this, row * 10);
}
void CDesignBase::Find(CDesignObjectBase*& object, int id) { FindElement(*this, object, id); }
void CDesignBase::Clear() {
    ++clears;
    for (Objects::iterator it = objects.begin(); it != objects.end(); ++it)
        delete *it;
    objects.clear();
    by_id.clear();
}
void CDesignBase::SetColor(unsigned long) { assert(false); }
void CDesignBase::SetColors(const unsigned long*) { assert(false); }
void CDesignBase::MultiplyColor(unsigned long) { assert(false); }
void CDesignBase::Draw() { ++panels; }
void CDesignBase::Draw(int) { assert(false); }
void CDesignBase::Draw(float, float) { assert(false); }
void CDesignBase::Draw(float, float, int) { assert(false); }
void CDesignNumber::Draw() { assert(false); }
void CDesignNumber::Draw(float, float) { assert(false); }
