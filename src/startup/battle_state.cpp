#include "background/manager.h"
#include "battle/info_manager.h"
#include "battle/weather.h"
#include "battle/screen_fade.h"
#include "input/font.h"

unsigned int g_CardHeight;
unsigned int g_CardWidth;
CardTextures g_SystemCardTextures;
TextureHandle g_CardBannerTexture;
CardMap g_SystemCards;
CFont g_CardFont;

int g_WeatherId;
int g_ForecastId;
short g_WeatherTimer;
unsigned char g_StageId;
int g_VisibleWeather;
int g_Difficulty;
float g_GroundHeight[kStageWidth];
unsigned int g_BattleFrame;
unsigned char g_StencilValue;

Camera g_Camera;
ScreenFade g_ScreenFade;
