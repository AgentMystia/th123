#pragma once

#include "graphics/design_elements.h"
#include "input/menu_cursor.h"

class CFont;
class CTile;

// Common sprites and layout objects are owned by the menu subsystem.
const int kUpperGearCount = 21;
const int kGearCount = 39;
enum MenuCursorPart { kCursorBar, kCursorRight, kCursorLeft };

extern CDesignBase g_UpperGears;
extern CDesignBase g_LowerGears;
extern CDesignSprite* g_Gears[kGearCount];
extern CDesignSprite* g_GearArms[2];
extern float g_GearTeeth[kGearCount];

extern CSprite g_MenuDoors[2];
extern TextureHandle g_DoorTextures[2];
extern CSprite g_MenuCursors[3];
extern TextureHandle g_MenuCursorTextures[3];
extern float g_CursorPhase;

extern CDesignBase g_ProfilePanel;
extern CDesignSprite* g_ProfileAnchor;
extern CDesignBase g_ProfileSelection;
extern MenuCursor g_ProfileCursor;
extern CDesignSprite* g_ProfileSlots[2];
extern CSprite g_ProfileSeat;
extern TextureHandle g_ProfileSeatTexture;
extern bool g_UseNetworkNames;

extern CTile g_RewardRows;
extern int g_RewardCount;
extern TextureHandle g_RewardsTexture;

extern CDesignBase g_DialogDesign;
extern CDesignSprite* g_DialogBox;
extern CDesignSprite* g_YesSelected;
extern CDesignSprite* g_NoSelected;
extern CDesignSprite* g_YesIdle;
extern CDesignSprite* g_NoIdle;
extern MenuCursor g_DialogCursor;
extern CFont g_DialogFont;
extern TextureHandle g_DialogTexture;
extern CSprite g_DialogText;
