#pragma once

#include "graphics/design.h"

#include <assert.h>

// A fixture may own an empty layout, but must never request a drawable one.
CDesignBase::CDesignBase() {}
void CDesignBase::SetColor(unsigned long) { assert(false); }
void CDesignBase::SetColors(const unsigned long*) { assert(false); }
void CDesignBase::MultiplyColor(unsigned long) { assert(false); }
void CDesignBase::Load(const char*) { assert(false); }
void CDesignBase::Clear() { assert(false); }
void CDesignBase::Draw() { assert(false); }
void CDesignBase::Draw(int) { assert(false); }
void CDesignBase::Draw(float, float) { assert(false); }
void CDesignBase::Draw(float, float, int) { assert(false); }
