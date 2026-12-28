#pragma once

#include "graphics/base_effect.h"

#pragma warning(push)
#pragma warning(disable: 4819)
// The C++ font helpers in d3dx9core.h assume an implicit receiver under
// CINTERFACE. Pull in only the COM effect declarations for this fake.
#define __D3DX9_H__
typedef struct ID3DXBuffer* LPD3DXBUFFER;
struct D3DXVECTOR4;
struct D3DXMATRIX;
#include <d3dx9shader.h>
#include <d3dx9effect.h>
#undef __D3DX9_H__
#pragma warning(pop)
