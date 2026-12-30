#include "fighters/utsuho.h"

#include "fighters/object_pool_impl.h"
#include "io/ini.h"

template class CharacterObjectManager<Utsuho, UtsuhoObject>;

Utsuho::Utsuho(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Utsuho, UtsuhoObject>(this);
    background = g_TextureManager.Load("data/character/utsuho/backA000.bmp", 0, 0);
    limit_effects = false;
    if (g_Ini.Open("configex123.ini") && g_Ini.ReadInt("etc", "limit") == 1) {
        limit_effects = true;
    }
}

Utsuho::~Utsuho() {
    g_TextureManager.Release(background);
}

void Utsuho::ResetRound() {
    shadow_offset = -6.0f;
    barrier_time = 0;
    glow_intensity = 0;
    CharacterEx::ResetRound();
    release_light_shot = false;
    unknown_89d = false;

    float args[3] = { 0.0f, 0.0f, 0.0f };
    Spawn(990, position.x + direction * attack_frame->anchor_x,
          position.y - attack_frame->anchor_y, direction, 1, args, 3);
    background_offset = 0.0f;
}
