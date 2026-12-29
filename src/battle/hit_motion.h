#pragma once

#include "battle/character.h"

namespace hit_motion {

__forceinline void ResetHitPose(CharacterEx& player) {
    player.clamp_horizontal = true;
    player.clamp_vertical = true;
    player.rotation.z = 0;
}

__forceinline void Launch(CharacterEx& player, float gravity) {
    player.speed.x = -player.knockback.x;
    player.speed.y = player.knockback.y;
    player.gravity.y = gravity;
}

__forceinline void ImpactEffects(CharacterEx& player) {
    player.CreateEffect(38, player.position.x - 50 * player.direction, player.position.y + 100,
                        player.direction, 1);
    player.CreateEffect(59, player.position.x - 50 * player.direction, player.position.y + 100,
                        player.direction, 1);
}

__forceinline void StopImpact(CharacterEx& player, float shake) {
    player.speed.x = 0;
    player.speed.y = 0;
    player.gravity.y = 0;
    player.ShakeCamera(shake);
    player.PlayCommonSound(22);
}

} // namespace hit_motion
