#include "graphics/design.h"

void CDesignBase::SetColor(unsigned long color) {
    for (Objects::iterator it = objects.begin(); it != objects.end(); ++it) {
        (*it)->SetColor(color);
    }
}

void CDesignBase::SetColors(const unsigned long* colors) {
    for (Objects::iterator it = objects.begin(); it != objects.end(); ++it) {
        (*it)->SetColors(colors);
    }
}

void CDesignBase::MultiplyColor(unsigned long color) {
    for (Objects::iterator it = objects.begin(); it != objects.end(); ++it) {
        (*it)->MultiplyColor(color);
    }
}

void CDesignBase::Draw() {
    for (; cursor != objects.end(); ++cursor) {
        (*cursor)->Draw();
    }
    cursor = objects.begin();
}

void CDesignBase::Draw(int stop_id) {
    CDesignObjectBase* stop;
    Find(stop, stop_id);
    for (; cursor != objects.end(); ++cursor) {
        (*cursor)->Draw();
        if (*cursor == stop) {
            ++cursor;
            break;
        }
    }
    if (cursor == objects.end()) {
        cursor = objects.begin();
    }
}

void CDesignBase::Draw(float x, float y) {
    for (; cursor != objects.end(); ++cursor) {
        (*cursor)->Draw(x, y);
    }
    cursor = objects.begin();
}

void CDesignBase::Draw(float x, float y, int stop_id) {
    CDesignObjectBase* stop;
    Find(stop, stop_id);
    for (; cursor != objects.end(); ++cursor) {
        (*cursor)->Draw(x, y);
        if (*cursor == stop) {
            ++cursor;
            break;
        }
    }
    if (cursor == objects.end()) {
        cursor = objects.begin();
    }
}

void CDesignBase::Clear() {
    while (!objects.empty()) {
        delete objects.back();
        objects.pop_back();
    }
    for (unsigned int i = 0; i < textures.size(); ++i) {
        g_TextureManager.Release(textures.at(i));
    }
    textures.clear();
    // Clear leaves the ID index and traversal cursor untouched.
}

void CDesignBase::Find(CDesignObjectBase*& object, int id) {
    Index::iterator it = by_id.find(id);
    if (it == by_id.end()) {
        object = 0;
    } else {
        object = it->second;
    }
}
