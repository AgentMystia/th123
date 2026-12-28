#include "battle/character.h"
#include "battle/effect_object.h"
#include "battle/info_manager.h"
#include "core/math.h"
#include "core/random.h"

namespace {

__forceinline void Emit(EffectObject& effect, short id, int count) {
    for (int i = 0; i < count; ++i) {
        effect.CreateEffect(id, effect.position.x, effect.position.y, effect.direction, 1);
    }
}

// Each child consumes random values upon creation. Keep the two variants interleaved.
__forceinline void EmitBurst(EffectObject& effect, int sparks, int pairs) {
    Emit(effect, 101, sparks);
    for (int i = 0; i < pairs; ++i) {
        Emit(effect, 102, 1);
        Emit(effect, 103, 1);
    }
}

__forceinline void StartHit(EffectObject& effect, short center, int sparks, int pairs) {
    if (!effect.sequence_time) {
        effect.rotation.z = static_cast<float>(RandomU32() % 360);
        if (center) {
            Emit(effect, center, 1);
        }
        EmitBurst(effect, sparks, pairs);
    }
}

__forceinline void AdjustWeather(EffectObject& effect, short amount) {
    if (g_WeatherId == Character::kNoWeather) {
        g_WeatherTimer += amount;
        if (g_WeatherTimer > 999) {
            g_WeatherTimer = 999;
        }
    } else if (g_WeatherTimer >= amount + 1) {
        g_WeatherTimer -= amount;
    } else {
        g_WeatherTimer = 1;
    }
    effect.PlayCommonSound(26);
    --effect.lifetime;
}

// Most effects run for one pass of their pattern, even when the pattern loops.
__forceinline void AdvanceOnce(EffectObject& effect) {
    if (effect.Advance()) {
        --effect.lifetime;
    }
}

__forceinline void UpdateBurst(EffectObject& effect, int sparks, int sound) {
    if (!effect.sequence_time) {
        if (sound) {
            effect.PlayCommonSound(sound);
        }
        Emit(effect, 104, 1);
        EmitBurst(effect, sparks, sparks / 2);
    }
    effect.scale.x += 0.3f;
    effect.scale.y += 0.3f;
    if (effect.channels.alpha > 10) {
        effect.channels.alpha -= 10;
    } else {
        --effect.lifetime;
        return;
    }
    AdvanceOnce(effect);
}

__forceinline void UpdateSpin(EffectObject& effect, int sound) {
    if (!effect.sequence_time) {
        effect.PlayCommonSound(sound);
    }
    effect.scale.x += 0.3f;
    effect.scale.y += 0.3f;
    if (effect.channels.alpha > 15) {
        effect.channels.alpha -= 15;
        effect.channels.green -= 15;
        effect.channels.blue -= 15;
    } else {
        --effect.lifetime;
        return;
    }
    effect.rotation.z -= 25;
    AdvanceOnce(effect);
}

__forceinline void UpdateSlash(EffectObject& effect) {
    if (!effect.sequence_time) {
        effect.rotation.z = static_cast<float>(RandomU32() % 40) - 20;
    }
    AdvanceOnce(effect);
}

__forceinline void UpdateSpark(EffectObject& effect) {
    if (!effect.sequence_time) {
        effect.rotation.z = static_cast<float>(RandomU32() % 360);
    }
    AdvanceOnce(effect);
}

__forceinline void UpdateRing(EffectObject& effect, float growth, unsigned char step) {
    effect.scale.y = effect.scale.x += growth;
    if (effect.channels.alpha > step) {
        effect.channels.alpha -= step;
        effect.channels.red -= step;
        effect.channels.green -= step;
    } else {
        --effect.lifetime;
    }
    AdvanceOnce(effect);
}

__forceinline void Bounce(EffectObject& effect, float friction) {
    effect.speed.y -= 0.3f;
    effect.speed.x *= friction;
    if (effect.speed.y + effect.position.y <= 0 && effect.speed.y < 0) {
        effect.speed.y = -effect.speed.y;
    }
    effect.position.x += effect.direction * effect.speed.x;
    effect.position.y += effect.speed.y;
}

} // namespace

void EffectObject::Update() {
    // Both gravity steps reuse one single-precision vertical displacement.
    // VC8 also folds identical tails of the per-action AdvanceOnce calls.
    float dy;
    switch (action) {
    case 1:
        StartHit(*this, 0, 4, 0);
        AdvanceOnce(*this);
        return;
    case 2:
        StartHit(*this, 0, 6, 3);
        AdvanceOnce(*this);
        return;
    case 3:
        StartHit(*this, 100, 8, 6);
        AdvanceOnce(*this);
        return;
    case 4:
        StartHit(*this, 104, 10, 6);
        AdvanceOnce(*this);
        return;
    case 5:
        StartHit(*this, 0, 4, 0);
        AdvanceOnce(*this);
        return;
    case 6:
        StartHit(*this, 0, 6, 3);
        AdvanceOnce(*this);
        return;
    case 7:
        StartHit(*this, 100, 8, 3);
        scale.y = scale.x += 0.1f;
        AdvanceOnce(*this);
        return;
    case 8:
        StartHit(*this, 100, 10, 5);
        scale.y = scale.x += 0.1f;
        AdvanceOnce(*this);
        return;
    case 9:
        UpdateSlash(*this);
        return;
    case 10:
        UpdateSlash(*this);
        return;
    case 11:
        UpdateSlash(*this);
        return;
    case 12:
        UpdateSlash(*this);
        return;
    case 13:
        if (!sequence_time) {
            Emit(*this, 105, 1);
            rotation.z = static_cast<float>(RandomU32() % 360);
            Emit(*this, 102, 4);
        }
        AdvanceOnce(*this);
        return;
    case 14:
        if (!sequence_time) {
            rotation.z = static_cast<float>(RandomU32() % 360);
            Emit(*this, 106, 1);
            Emit(*this, 102, 6);
        }
        AdvanceOnce(*this);
        return;
    case 15:
        UpdateSpark(*this);
        return;
    case 16:
        UpdateSpark(*this);
        return;
    case 38:
        UpdateSpark(*this);
        return;
    case 50:
        if (!sequence_time) {
            Emit(*this, 101, 4);
        }
        AdvanceOnce(*this);
        return;
    case 51:
        if (!sequence_time) {
            Emit(*this, 103, 4);
        }
        AdvanceOnce(*this);
        return;
    case 52:
        if (!sequence_time) {
            PlayCommonSound(37);
            Emit(*this, 101, 3);
        }
        AdvanceOnce(*this);
        return;
    case 53:
        if (!sequence_time) {
            PlayCommonSound(38);
            Emit(*this, 104, 1);
            EmitBurst(*this, 16, 8);
            Emit(*this, 200, 6);
            Emit(*this, 201, 10);
        }
        rotation.z += 5;
        scale.x += 0.3f;
        scale.y += 0.3f;
        if (channels.alpha > 10) {
            channels.alpha -= 10;
            channels.red -= 10;
            channels.green -= 10;
        } else {
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    case 54:
        UpdateBurst(*this, 8, 25);
        return;
    case 58:
    case 59:
        scale.y = scale.x += 0.4f;
        if (channels.alpha > 20) {
            channels.alpha -= 20;
        } else {
            --lifetime;
        }
        AdvanceOnce(*this);
        return;
    case 61:
        if (!sequence_time) {
            PlayCommonSound(43);
        }
        scale.x += 0.3f;
        scale.y += 0.3f;
        if (channels.alpha > 20) {
            channels.alpha -= 20;
            channels.red -= 20;
            channels.green -= 20;
        } else {
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    case 62:
        if (!sequence_time) {
            PlayCommonSound(45);
            Emit(*this, 113, 1);
        }
        scale.x += 0.2f;
        scale.y += 0.2f;
        if (channels.alpha > 25) {
            channels.alpha -= 25;
            channels.red -= 25;
            channels.green -= 25;
        } else {
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    case 63:
        if (!sequence_time) {
            PlayCommonSound(43);
            CreateEffect(60, position.x, position.y, direction, -1);
        }
        scale.x += 0.1f;
        scale.y += 0.15f;
        AdvanceOnce(*this);
        return;
    case 64:
        UpdateBurst(*this, 16, 50);
        return;
    case 65:
        UpdateBurst(*this, 16, 0);
        return;
    case 66:
        UpdateBurst(*this, 16, 0);
        return;
    case 67:
        UpdateBurst(*this, 16, 0);
        return;
    case 68:
        UpdateBurst(*this, 16, 0);
        return;
    case 69:
        UpdateSpin(*this, 35);
        return;
    case 70:
        UpdateSpin(*this, 53);
        return;
    case 71:
        if (!sequence_time) {
            PlayCommonSound(54);
        }
        if (!frame) {
            scale.y = scale.x *= 0.8f;
        }
        if (frame == 1) {
            scale.y = scale.x += 0.3f;
            rotation.z -= 25;
            if (channels.alpha <= 15) {
                --lifetime;
                return;
            }
            channels.alpha -= 15;
            channels.blue -= 15;
        }
        AdvanceOnce(*this);
        return;
    case 100:
        UpdateRing(*this, 0.5f, 20);
        return;
    case 101:
        dy = speed.y - 1;
        speed.y = dy;
        position.x += speed.x;
        position.y += dy;
        if (dy < 0 && position.y < 0 && RandomU32() % 100 < 15) {
            speed.y = -speed.y * 0.5f;
        }
        if (channels.alpha > 20) {
            channels.alpha -= 20;
            channels.red -= 20;
            channels.green -= 20;
        } else {
            --lifetime;
            return;
        }
        scale.y = scale.x *= 0.8f;
        if (scale.x <= 0) {
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    case 102:
    case 103:
        position.x += direction * speed.x;
        position.y += speed.y;
        if (channels.alpha > 10) {
            channels.alpha -= 10;
        } else {
            --lifetime;
        }
        scale.y *= 0.98f;
        scale.x += 0.05f;
        AdvanceOnce(*this);
        return;
    case 104:
        UpdateRing(*this, 1.25f, 20);
        return;
    case 105:
        UpdateRing(*this, 0.15f, 15);
        return;
    case 60:
    case 106:
        UpdateRing(*this, 0.4f, 20);
        return;
    case 112:
    case 137: {
        // These two rings track a fighter until the limit state ends.
        if (!owner) {
            --lifetime;
            return;
        }
        position.x = owner->position.x;
        position.y = owner->position.y + 100;
        parameters[0] -= 0.3f;
        if (parameters[0] < 1) {
            parameters[0] = 1;
        }
        parameters[1] += 3;
        if (action == 137) {
            rotation.z += 1;
            scale.x = (Sin(parameters[1]) * 0.1f + 1.1f) * parameters[0];
        } else {
            scale.x = (Sin(parameters[1]) * 0.1f + 1) * parameters[0];
            rotation.z -= 1;
        }
        scale.y = scale.x;
        if (frame == 0) {
            Character* player = static_cast<Character*>(owner);
            if ((player->limit < 100 || player->action == Character::kLastDown) &&
                player->owner->story_immunity <= 0) {
                frame = 1;
                frame_time = 0;
                return;
            }
        }
        if (frame == 1) {
            if (channels.alpha > 20) {
                channels.alpha -= 20;
                channels.red -= 20;
                channels.green -= 20;
            } else {
                --lifetime;
                return;
            }
        }
        AdvanceOnce(*this);
        return;
    }
    case 113:
        scale.x += 0.4f;
        scale.y += 0.4f;
        if (channels.alpha > 15) {
            channels.alpha -= 15;
            channels.red -= 15;
            channels.green -= 15;
        } else {
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    case 115:
        if (!sequence_time) {
            rotation.z = static_cast<float>(RandomU32() % 360);
            scale.y = scale.x = 2;
        }
        rotation.z += 2;
        if (frame == 41) {
            if (channels.alpha >= 5) {
                channels.alpha -= 5;
            } else {
                --lifetime;
                return;
            }
        }
        AdvanceOnce(*this);
        return;
    case 123:
        if (!sequence_time) {
            speed.y = -10;
        }
        if (channels.alpha >= 15) {
            channels.alpha -= 15;
            channels.red -= 15;
            channels.green -= 15;
        } else {
            --lifetime;
            return;
        }
        position.y += speed.y;
        AdvanceOnce(*this);
        return;
    case 124:
        if (!sequence_time) {
            speed.x = -10;
        }
        if (channels.alpha >= 15) {
            channels.alpha -= 15;
            channels.red -= 15;
            channels.green -= 15;
        } else {
            --lifetime;
            return;
        }
        position.x += direction * speed.x;
        AdvanceOnce(*this);
        return;
    case 125:
        scale.y = scale.x += 0.2f;
        if (channels.alpha >= 25) {
            channels.alpha -= 25;
            channels.red -= 25;
            channels.green -= 25;
        } else {
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    case 126:
    case 127:
    case 128:
    case 129:
    case 138:
        AdvanceOnce(*this);
        return;
    case 136:
        scale.x -= 0.005f;
        scale.y += 0.02f;
        position.y += 15;
        channels.alpha = static_cast<unsigned char>(Sin(sequence_time * 6) * 255);
        if (sequence_time * 6 >= 180) {
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    case 131:
    case 132:
    case 133:
    case 134:
    case 139:
        if (!sequence_time) {
            speed.y = 20;
        }
        dy = speed.y - 1;
        speed.y = dy;
        if (dy < 1) {
            speed.y = 1;
        }
        scale.x += 0.1f;
        if (scale.x > 1) {
            scale.x = 1;
        }
        scale.y = scale.x;
        if (sequence_time >= 60) {
            if (channels.alpha > 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
        }
        position.y += speed.y;
        AdvanceOnce(*this);
        return;
    case 140:
        scale.x += parameters[0] * 0.5f;
        parameters[0] *= 0.94f;
        scale.y = scale.x;
        if (channels.alpha >= 5) {
            channels.alpha -= 5;
            channels.red -= 5;
            channels.green -= 5;
        } else {
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    case 141:
        scale.y = scale.x *= 0.85f;
        if (channels.alpha >= 15) {
            channels.alpha -= 15;
            channels.red -= 15;
            channels.green -= 15;
        } else {
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    case 135:
    case 142:
        scale.y = scale.x += 0.3f;
        if (channels.alpha >= 15) {
            channels.alpha -= 15;
        } else {
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    case 150:
    case 152:
    case 154:
        scale.y = scale.x += 0.15f;
        if (channels.alpha >= 15) {
            channels.alpha -= 15;
        } else {
            --lifetime;
            return;
        }
        AdvanceOnce(*this);
        return;
    case 151:
    case 153:
    case 155:
        if (!parameters[0]) {
            if (channels.alpha < 240) {
                channels.alpha += 15;
            } else {
                channels.alpha = 255;
                parameters[0] = 1;
            }
        } else {
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
        }
        position.y += 10;
        AdvanceOnce(*this);
        return;
    case 160:
        // Leave a trail behind the spent card every six ticks.
        if (sequence_time >= 25) {
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                --lifetime;
                return;
            }
        }
        if (!(sequence_time % 6)) {
            CreateEffect(161, position.x, position.y, direction, -1);
        }
        rotation.z += 6;
        Bounce(*this, 0.96f);
        AdvanceOnce(*this);
        return;
    case 161:
        if (channels.alpha >= 15) {
            channels.alpha -= 15;
        } else {
            --lifetime;
            return;
        }
        speed.y -= 0.005f;
        position.y += speed.y;
        AdvanceOnce(*this);
        return;
    case 162:
    case 163:
    case 164:
        if (channels.alpha >= static_cast<char>(parameters[0])) {
            channels.alpha -= static_cast<char>(parameters[0]);
        } else {
            --lifetime;
            return;
        }
        rotation.z += parameters[1];
        Bounce(*this, 0.92f);
        AdvanceOnce(*this);
        return;
    case 165:
        if (channels.alpha >= 15) {
            channels.alpha -= 15;
        } else {
            --lifetime;
            return;
        }
        rotation.z -= 15;
        scale.y = scale.x += 0.3f;
        AdvanceOnce(*this);
        return;
    case 200:
        // Both weather particles draw the speed before the angle.
        if (!sequence_time) {
            float magnitude = static_cast<float>(RandomRange(10)) + 5;
            SetVelocity(-static_cast<float>(RandomRange(180)), magnitude);
        }
        rotation.z += 6;
        speed.y -= 0.5f;
        if (RandomRange(100) < 20) {
            Emit(*this, 202, 1);
        }
        if (speed.y < 0 && position.y < 0) {
            if (RandomRange(100) < 20) {
                speed.y = -speed.y * 0.5f;
            }
            sequence_time = 60;
        }
        if (sequence_time > 60) {
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                AdjustWeather(*this, 40);
                return;
            }
        }
        position.x += direction * speed.x;
        position.y += speed.y;
        AdvanceOnce(*this);
        return;
    case 201:
        if (!sequence_time) {
            float magnitude = static_cast<float>(RandomRange(8)) + 4;
            SetVelocity(-static_cast<float>(RandomRange(180)), magnitude);
        }
        rotation.z -= 12;
        speed.y -= 0.25f;
        if (RandomRange(100) < 10) {
            Emit(*this, 202, 1);
        }
        if (speed.y < 0 && position.y < 0) {
            if (RandomRange(100) < 20) {
                speed.y = -speed.y * 0.5f;
            }
            sequence_time = 60;
        }
        if (sequence_time > 60) {
            if (channels.alpha >= 15) {
                channels.alpha -= 15;
            } else {
                AdjustWeather(*this, 5);
                return;
            }
        }
        position.x += direction * speed.x;
        position.y += speed.y;
        AdvanceOnce(*this);
        return;
    case 202:
        if (!sequence_time) {
            SetVelocity(-static_cast<float>(RandomRange(360)), 1);
        }
        speed.y -= 0.05f;
        if (scale.x > 0) {
            scale.x -= 0.01f;
            scale.y -= 0.01f;
        }
        if (channels.alpha >= 15) {
            channels.alpha -= 15;
        } else {
            --lifetime;
            return;
        }
        channels.blue -= 10;
        channels.green -= 10;
        position.x += direction * speed.x;
        position.y += speed.y;
        AdvanceOnce(*this);
        return;
    case 300:
        // This pattern keeps playing across sequence wraps.
        Advance();
        return;
    }
}
