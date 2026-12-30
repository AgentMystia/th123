#include "core/vc8_new.h"
#include "input/menu_assets.h"
#include "input/file_list.h"
#include "input/font.h"
#include "graphics/tile.h"

// VC8 emits a single initializer array in declaration order for the shared
// menu objects. Keep the texture handles before the sprites that use them.
CFont g_DialogFont;
TextureHandle g_DoorTextures[2];
CSprite g_MenuDoors[2];
TextureHandle g_MenuCursorTextures[3];
CSprite g_MenuCursors[3];
TextureHandle g_DialogTexture;
CSprite g_DialogText;

CTile g_RewardRows;
int g_RewardCount;
TextureHandle g_RewardsTexture;
CProfileList g_ProfileList;

TextureHandle g_ProfileSeatTexture;
CSprite g_ProfileSeat;
CDesignBase g_ProfileSelection;
CDesignSprite* g_ProfileSlots[2];
CDesignSprite* g_ProfileAnchor;
CDesignBase g_ProfilePanel;

CDesignBase g_DialogDesign;
CDesignSprite* g_DialogBox;
CDesignSprite* g_YesSelected;
CDesignSprite* g_NoSelected;
CDesignSprite* g_YesIdle;
CDesignSprite* g_NoIdle;
MenuCursor g_DialogCursor;
CDesignBase g_UpperGears;
CDesignBase g_LowerGears;
