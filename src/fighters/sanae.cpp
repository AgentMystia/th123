#include "fighters/sanae.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Sanae, SanaeObject>;

Sanae::Sanae(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Sanae, SanaeObject>(this);
}

namespace {

// Gauge coordinates use the 640-pixel screen, mirrored for the second player.
__forceinline void SpawnGauge(Sanae& player, float* args, float part, float x, float y) {
    args[2] = part;
    if (!player.player_index)
        player.Spawn(996, x, y, 1, 3, args, 3);
    else
        player.Spawn(996, 640.0f - x, y, -1, 3, args, 3);
}

} // namespace

void Sanae::ResetRound() {
    wind_speed = 0.0f;
    wind_angle = 0.0f;
    wind_direction = 0;
    assist_active[0] = false;
    assist_active[1] = false;
    shadow_offset = -6.0f;
    assist_cooldowns[0] = 0;
    assist_cooldowns[1] = 0;
    assist_durations[0] = 0;
    assist_durations[1] = 0;
    unknown_8ae = false;
    CharacterEx::ResetRound();

    if (control_mode == kStoryOpponent)
        return;

    float args[3] = { 0.0f, 0.0f, 0.0f };
    SpawnGauge(*this, args, 2.0f, 152.0f, 375.0f);
    SpawnGauge(*this, args, 1.0f, 56.0f, 376.0f);
    SpawnGauge(*this, args, 3.0f, 161.0f, 422.0f);
    SpawnGauge(*this, args, 5.0f, 256.0f, 422.0f);
    SpawnGauge(*this, args, 7.0f, 161.0f, 422.0f);
    SpawnGauge(*this, args, 8.0f, 256.0f, 422.0f);
}
