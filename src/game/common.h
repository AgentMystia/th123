#pragma once

#include "graphics/number.h"

extern CNumber g_FrameRateNumber;
extern TextureHandle g_FrameRateTexture;

void DrawFrameRate();
void CreateCommonManagers();
void DestroyCommonManagers();
