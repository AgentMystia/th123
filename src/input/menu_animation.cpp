#include "input/menu.h"
#include "input/menu_assets.h"
#include "core/math.h"

float g_CursorPhase;
float g_GearTeeth[kGearCount];
CDesignSprite* g_Gears[kGearCount];
CDesignSprite* g_GearArms[2];

struct GearAngles {
    float angle[kGearCount];

    // Meshing gears reverse direction and have equal tangential speed.
    __forceinline void Drive(int from, int to) {
        angle[to] = -angle[from] * g_GearTeeth[from] / g_GearTeeth[to];
    }
};

void AnimateMenu() {
    g_CursorPhase += 0.4f;

    // Gear indices 0 through 20 correspond to design IDs 100 through 120.
    GearAngles gears;
    gears.angle[20] = g_CursorPhase;
    gears.Drive(20, 19);
    gears.Drive(19, 7);
    gears.Drive(7, 8);
    gears.Drive(8, 9);
    gears.Drive(9, 10);
    gears.Drive(10, 18);
    gears.angle[11] = gears.angle[18];
    gears.Drive(11, 14);
    gears.Drive(14, 6);
    gears.Drive(6, 17);
    gears.angle[15] = gears.angle[17];
    gears.Drive(15, 12);

    gears.angle[1] = g_CursorPhase * 0.25f;
    gears.angle[4] = g_CursorPhase * 0.5f;
    gears.angle[16] = gears.angle[20];
    gears.angle[5] = gears.angle[19];
    gears.Drive(5, 2);
    gears.Drive(2, 3);
    gears.angle[0] = gears.angle[3];
    gears.angle[13] = gears.angle[6];

    // The lower set uses design IDs 200 through 217.
    gears.angle[27] = g_CursorPhase * 0.25f;
    gears.Drive(27, 21);
    gears.Drive(21, 22);
    gears.angle[23] = g_CursorPhase;
    gears.Drive(23, 28);
    gears.angle[31] = g_CursorPhase;
    gears.Drive(31, 38);
    gears.Drive(38, 37);
    gears.angle[30] = gears.angle[31];
    gears.Drive(30, 36);
    gears.Drive(36, 33);
    gears.Drive(33, 35);
    gears.Drive(35, 32);
    gears.angle[29] = gears.angle[31];
    gears.angle[34] = gears.angle[31];
    gears.angle[26] = gears.angle[31];
    gears.Drive(26, 24);
    gears.Drive(24, 25);

    for (int i = 0; i < kGearCount; ++i) {
        g_Gears[i]->sprite.transform.rotation = gears.angle[i];
    }

    const float phase = gears.angle[31] - 90.0f;
    g_GearArms[0]->offset.x = Cos(phase) * 43.0f;
    g_GearArms[1]->offset.x = g_GearArms[0]->offset.x;
    g_GearArms[0]->offset.y = 43.0f + Sin(phase) * 43.0f;
    g_GearArms[1]->offset.y = g_GearArms[0]->offset.y;
}
