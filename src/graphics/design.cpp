#include "graphics/design_elements.h"
#include "graphics/design_lookup.h"

CDesignBase::CDesignBase() {}

void CDesignBase::Find(CDesignSprite*& sprite, int id) throw() {
    FindElement(*this, sprite, id);
}

void CDesignBase::Find(CDesignGage*& gage, int id) {
    FindElement(*this, gage, id);
}

void CDesignBase::Find(CDesignNumber*& number, int id) {
    FindElement(*this, number, id);
}
