#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/sakuya.h"
#include "fighters/sakuya_skills.h"
#include "fighters/spell_update.h"

namespace sakuya_update {

using namespace action_update;

__forceinline void StopForSpell(Sakuya& fighter, int x, int y) {
    fighter.SetTimeStop(40);
    fighter.freeze_time = 0;
    fighter.slow_time = 0;
    SpellFlash(fighter, x, y);
    SpendSpellCard(fighter);
}

__forceinline void GroundSpell(Sakuya& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(5, 2);
}

__forceinline void ClockSpell(Sakuya& fighter, int id, int sound) {
    float shot[3];
    shot[0] = 0;
    shot[1] = 0;
    shot[2] = 0;
    fighter.Spawn(id, 640, 480, 1, -2, shot, 3);
    fighter.PlayCharacterSound(sound);
}

__forceinline void RevolvingKnife(Sakuya& fighter, int id, float* shot, int count, int radius) {
    fighter.Spawn(id, fighter.position.x + Cos(-shot[0]) * radius * fighter.direction,
                  fighter.position.y + 150 + Sin(-shot[0]) * radius, fighter.direction, 1, shot,
                  count);
}

__forceinline void Dial(Sakuya& fighter, ShotStance stance) {
    if (stance == kGroundShot || fighter.sequence == 4) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            return;
        }
    }
    if (stance == kGroundShot || fighter.sequence <= 2) {
        fighter.SetSpellBackground(5, 2);
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 3 == 0 && fighter.sequence_time <= 60) {
            float shot[4];
            shot[1] = 2;
            shot[2] = 8;
            for (float i = 0; i < 3; i += 1.0f) {
                shot[0] = static_cast<float>(i * 120) + fighter.action_values[0];
                shot[3] = 3;
                RevolvingKnife(fighter, 853, shot, 4, 60);
            }
            fighter.action_values[0] += 8;
        }
        if (fighter.sequence_time > 135) {
            fighter.NextSequence();
            if (stance == kAirShot) {
                fighter.gravity.y = 0.35f;
            }
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(51);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        StopForSpell(fighter, -23, 158);
    }
}

__forceinline void GroundClockBurst(Sakuya& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(5, 2);
    if (fighter.sequence == 1 && fighter.sequence_time > 36) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3)) {
            StopForSpell(fighter, -23, 158);
        }
        if (EnteredFrame(fighter, 8)) {
            fighter.PlayCharacterSound(15);
            for (float i = 0; i < 30; i += 1.0f) {
                float shot[4];
                shot[0] = i * 12;
                shot[1] = 6;
                shot[2] = 0;
                RevolvingKnife(fighter, 856, shot, 3, 100);
            }
        }
    }
}

enum StreamKind { kDoubleStream, kTripleStream };

__forceinline void StreamWave(Sakuya& fighter, StreamKind kind) {
    int id = kind == kDoubleStream ? 852 : 855;
    float shot[3];
    shot[0] = 0;
    shot[1] = 0;
    shot[2] = 0;
    fighter.Spawn(id, fighter.position.x + 60 * fighter.direction, fighter.position.y + 130,
                  fighter.direction, 1, shot, 3);
    shot[2] = 1;
    if (kind == kDoubleStream) {
        fighter.Spawn(id, fighter.position.x + 60 * fighter.direction, fighter.position.y + 130,
                      fighter.direction, 1, shot, 3);
    } else {
        fighter.Spawn(id, fighter.position.x - 640 * fighter.direction,
                      fighter.position.y + 300 - RandomRange(400), fighter.direction, 1, shot, 3);
        shot[2] = 2;
        fighter.Spawn(id, fighter.position.x + 60 * fighter.direction, fighter.position.y + 130,
                      fighter.direction, 1, shot, 3);
    }
    fighter.PlayCharacterSound(54);
}

__forceinline void RandomKnife(Sakuya& fighter) {
    float shot[3];
    shot[0] = RandomRange(60) - 30.0f;
    if (fighter.sequence_time % 10 == 0) {
        shot[1] = RandomRange(50) * 0.1f + 15;
        shot[2] = 1;
        fighter.PlayCharacterSound(2);
    } else {
        shot[1] = RandomRange(50) * 0.1f + 10;
        shot[2] = 0;
    }
    fighter.Spawn(857, fighter.position.x + (Cos(-shot[0]) * 200 - 100) * fighter.direction,
                  fighter.position.y + 110 + Sin(-shot[0]) * 200, fighter.direction, 1, shot, 3);
}

__forceinline void RandomStream(Sakuya& fighter) {
    if (!fighter.sequence || fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(5, 2);
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 2 == 0) {
            RandomKnife(fighter);
        }
        if (fighter.sequence_time > 90) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            fighter.Stop();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        StopForSpell(fighter, 30, 85);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = 0.5f;
        fighter.speed.y = 0.9f;
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void ForwardClock(Sakuya& fighter, bool aimed) {
    GroundSpell(fighter);
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3)) {
            StopForSpell(fighter, -35, 155);
        }
        if (EnteredFrame(fighter, 6)) {
            float shot[4];
            shot[0] = 2;
            if (aimed && fighter.input.vertical) {
                shot[0] = 88;
            }
            shot[1] = aimed ? 100.0f : 150.0f;
            shot[2] = 0;
            shot[3] = aimed ? 14.0f : 0.0f;
            fighter.Spawn(aimed ? 858 : 860, fighter.position.x + 100 * fighter.direction,
                          fighter.position.y + 110, fighter.direction, 1, shot, 4);
            fighter.PlayCharacterSound(15);
        }
    }
}

__forceinline void SlowDial(Sakuya& fighter) {
    GroundSpell(fighter);
    if (fighter.sequence == 1 && fighter.sequence_time >= 40) {
        fighter.NextSequence();
    }
    if (fighter.sequence == 4 && fighter.sequence_time >= 45) {
        fighter.NextSequence();
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 2)) {
        fighter.SetTimeStop(40);
        SpellFlash(fighter, 26, 88);
        fighter.UseCard(0, 0, 60);
        fighter.ReduceCardWeather();
        fighter.freeze_time = 0;
        fighter.slow_time = 0;
        fighter.AdvanceWeather();
    }
    if (EnteredSequence(fighter, 4)) {
        float shot[3];
        shot[1] = 25;
        shot[2] = 0;
        for (float i = 0; i < 10; i += 1.0f) {
            shot[0] = i * 36;
            fighter.Spawn(859, fighter.position.x, fighter.position.y + 130, 1, -1, shot, 3);
        }
        shot[1] = 10;
        for (float i = 0; i < 10; i += 1.0f) {
            shot[0] = i * 36 + 18;
            fighter.Spawn(859, fighter.position.x, fighter.position.y + 130, 1, -1, shot, 3);
        }
        shot[0] = static_cast<float>(RandomRange(360));
        shot[1] = 15;
        shot[2] = 4;
        fighter.Spawn(859, fighter.position.x, fighter.position.y + 130, fighter.direction, 1, shot,
                      3);
        shot[1] = 15;
        shot[2] = 5;
        fighter.Spawn(859, fighter.position.x, fighter.position.y + 130, fighter.direction, 1, shot,
                      3);
        shot[1] = -15;
        shot[2] = 6;
        fighter.Spawn(859, fighter.position.x, fighter.position.y + 130, fighter.direction, 1, shot,
                      3);
        SkillFlash(fighter);
        fighter.PlayCharacterSound(53);
    }
}

__forceinline void TimeKnife(Sakuya& fighter, float* shot) {
    fighter.Spawn(861, fighter.position.x + (Cos(-shot[0]) * 100 - 200) * fighter.direction,
                  fighter.position.y + 100 + Sin(-shot[0]) * 100, fighter.direction, 1, shot, 4);
}

} // namespace sakuya_update
