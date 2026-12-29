#pragma once

#include "battle/character.h"
#include "battle/info_manager.h"

namespace hit_update {

__forceinline void HitWall(CharacterEx& player, float amount, bool use_timer) {
    if (player.WallDirection() && player.speed.x < 0) {
        player.speed.x += amount;
        if (player.speed.x > 0) {
            player.speed.x = 0;
        }
        if (player.struck_by_melee) {
            if (use_timer) {
                player.recoil_x = player.action_data[0] * -2.0f;
            } else {
                player.recoil_x = player.speed.x;
            }
        }
    }
}

__forceinline void SaveImpact(CharacterEx& player) {
    // The conversion precedes scaling, so fractional velocity is discarded.
    player.action_data[0] = static_cast<short>(player.speed.x) * 100;
    player.action_data[1] = static_cast<short>(player.speed.y) * 100;
    player.Stop();
}

__forceinline void ShortenBounceWeather(CharacterEx& player) {
    if (player.weather == 18) {
        g_WeatherTimer = static_cast<short>(g_WeatherTimer * 0.75f);
    }
}

__forceinline void KnockDown(CharacterEx& player, bool use_ground, float shake) {
    if (player.weather_bounce) {
        ShortenBounceWeather(player);
        SaveImpact(player);
        player.position.y = player.GroundHeight();
        player.SetAction(89);
        player.ShakeCamera(5);
        player.PlayCommonSound(22);
    } else {
        SaveImpact(player);
        player.position.y = use_ground ? player.GroundHeight() : 0;
        player.SetAction(97);
        player.ShakeCamera(shake);
        player.PlayCommonSound(22);
    }
}

__forceinline bool PastApex(CharacterEx& player) {
    if (player.sequence == 1 && player.speed.y < 2) {
        player.NextSequence();
        return true;
    }
    return false;
}

__forceinline bool BounceOffWall(CharacterEx& player) {
    if (player.WallDirection() && (player.speed.x <= -25 || player.weather_bounce)) {
        ShortenBounceWeather(player);
        player.SetAction(76);
        return true;
    }
    if (player.WallDirection() && player.speed.x <= -15) {
        player.SetAction(78);
        return true;
    }
    return false;
}

__forceinline void SelectAirSequence(CharacterEx& player) {
    if (player.speed.x == 0) {
        player.SetSequence(3);
    } else {
        player.SetSequence(2);
    }
}

__forceinline void UpdateSpinTimer(CharacterEx& player) {
    if (--player.action_data[0] < 0) {
        player.action_data[0] = 0;
    }
    HitWall(player, 2.5f, true);
}

// Landing and the end of a bounce issue the sound on opposite sides of
// SetAction. The virtual callback and the transform reset separate them.
__forceinline void LandSpin(CharacterEx& player, bool use_ground) {
    player.PlayCommonSound(22);
    SaveImpact(player);
    player.position.y = use_ground ? player.GroundHeight() : 0;
    player.SetAction(97);
    player.rotation.z = 0;
    player.ShakeCamera(2);
    player.Reset();
}

__forceinline void FinishBounce(CharacterEx& player, short action, bool use_ground) {
    SaveImpact(player);
    player.position.y = use_ground ? player.GroundHeight() : 0;
    player.SetAction(action);
    player.rotation.z = 0;
    player.ShakeCamera(2);
    player.Reset();
    player.PlayCommonSound(22);
}

} // namespace hit_update
