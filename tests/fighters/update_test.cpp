#include "action_fixture.h"

#include "fighters/youmu.h"
#include "input/progress.h"

// Exercise the player's update and real animation callbacks with synthetic
// frames. The companion's own animation and input are independent.
template CHandleManagerEx<YoumuObject>::~CHandleManagerEx();
void Youmu::HandleInput() { assert(false); }
void Youmu::CpuInput() { assert(false); }
void Youmu::StoryInput() { assert(false); }
bool Youmu::HandleCustomEvent(int) { assert(false); return false; }
void YoumuObject::InitializeAction() { assert(attack_frame == frame_data); }
void YoumuObject::Update() { assert(false); }

GameProgress* GetGameProgress() { assert(false); return 0; }
void GameProgress::RecordStoryCard(int, int, int) { assert(false); }
void GameProgress::CompleteStoryCard(int, int, int, int) { assert(false); }
void Character::RemoveTopCard() { assert(false); }

namespace {

void TestYoumuTicks() {
    Setup setup(kYoumu);
    Youmu fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;

    // These timers run before both hit stop and time stop.
    fighter.companion_delay = 3;
    fighter.echo_time = 2;
    fighter.suppress_card_gain = 1;
    fighter.card_gain_scale = 1;
    fighter.hit_stop = 1;
    fighter.Update();
    assert(fighter.center_x == 0 && fighter.center_y == 90 && !fighter.frame_time);
    assert(fighter.companion_delay == 2 && fighter.echo_time == 1);
    assert(!fighter.card_gain_scale);
    fighter.hit_stop = 0;
    fighter.time_stop = 1;
    fighter.Update();
    assert(fighter.companion_delay == 1 && !fighter.echo_time && fighter.suppress_card_gain);
    fighter.Update();
    assert(!fighter.companion_delay && !fighter.suppress_card_gain && !fighter.frame_time);
    fighter.time_stop = 0;

    fighter.speed.x = 0.5f;
    fighter.preserve_speed = true;
    fighter.Update();
    assert(!fighter.speed.x && fighter.preserve_speed);
    fighter.Update();
    assert(!fighter.preserve_speed && fighter.frame_time == 2);

    fighter.SetAction(302);
    fighter.input.buttons[0] = 1;
    fighter.SetFrame(3);
    fighter.frame_time = 4;
    fighter.Update();
    assert(fighter.sequence == 1 && fighter.charging);
    effects.Check(fighter, 62, fighter.position.x + 70, 106, 1);

    fighter.SetAction(302);
    fighter.input.buttons[0] = 0;
    fighter.SetFrame(3);
    fighter.frame_time = 4;
    fighter.Update();
    assert(fighter.sequence == 0 && !fighter.charging && fighter.speed.x == 20);
    assert(effects.calls == 1);

    fighter.skill_levels[1] = 2;
    fighter.spirit = 1000;
    fighter.SetAction(521);
    fighter.Update();
    assert(fighter.speed.x == 15.25f && fighter.spirit == 800);
    effects.Check(fighter, 128, fighter.position.x + 200, 0, -1);
    fighter.Update();
    assert(fighter.speed.x == 14.5f && fighter.spirit == 800);

    fighter.SetAction(530);
    fighter.collision = AttackObject::kParried;
    fighter.Update();
    assert(fighter.sequence == 1 && !fighter.frame_time);
    assert(fighter.collision == AttackObject::kNoContact && fighter.collision_limit == 1);
}

void TestMovement() {
    Setup setup(kYoumu);
    Youmu fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;

    fighter.horizontal_scale = 1.5f;
    fighter.speed_bonus = 2;
    fighter.SetAction(Character::kWalkForward);
    fighter.Update();
    assert(fighter.speed.x == 7);
    fighter.SetAction(Character::kWalkBack);
    fighter.Update();
    assert(fighter.speed.x == -7);

    // The impulse belongs to the first frame of the second sequence.
    fighter.horizontal_scale = 1;
    fighter.speed_bonus = 0;
    fighter.SetAction(Character::kJumpForward);
    fighter.SetFrame(15);
    fighter.frame_time = 4;
    fighter.Update();
    assert(fighter.sequence == 1 && !fighter.sequence_time);
    assert(fighter.speed.x == 6.5f && fighter.speed.y == 16);
    assert(fighter.gravity.y == 0.8f && !fighter.preserve_speed);
    fighter.position.y = 100;
    fighter.Update();
    assert(fighter.speed.y == 15.2f);
    fighter.position.y = -1;
    fighter.speed.y = 0;
    fighter.Update();
    assert(fighter.action == Character::kLand && !fighter.frame_time);
    assert(!fighter.speed.x && !fighter.speed.y && !fighter.position.y);

    // The aerial shot has its own landing sequence. The attack survives.
    fighter.SetAction(507);
    fighter.position.y = -1;
    fighter.speed.y = -2;
    fighter.Update();
    assert(fighter.action == 507 && fighter.sequence == 1 && !fighter.frame_time);
    assert(!fighter.position.y && !fighter.speed.y);
    fighter.Update();
    assert(fighter.sequence == 1 && fighter.frame_time == 1);
}

void TestFlightRelease() {
    Setup setup(kYoumu);
    Youmu fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;

    fighter.position.y = 100;
    fighter.direction = 1;
    fighter.weather = Character::kNoWeather;
    fighter.spirit = 1000;
    fighter.SetAction(Character::kFlight);
    fighter.SetSequence(1);
    fighter.action_data[1] = 0;
    fighter.action_values[1] = 0;
    fighter.input.buttons[3] = 0;
    for (int i = 1; i <= 10; ++i) {
        fighter.Update();
        assert(fighter.sequence == 1 && fighter.action_data[3] == i);
        assert(fighter.speed.x == 14.5f && !fighter.speed.y);
        assert(fighter.spirit == 1000 - i * 12);
    }
    assert(effects.calls == 2);
    fighter.Update();
    assert(fighter.sequence == 5 && fighter.spirit == 868);
    fighter.Update();
    assert(fighter.speed.y == -0.6f && fighter.spirit == 868);

    // In weather 0, flight costs half as much. Exhaustion still takes
    // precedence over both the minimum duration and a held D button.
    fighter.weather = Character::kFreeGuardEscape;
    fighter.spirit = 11;
    fighter.SetAction(Character::kFlight);
    fighter.SetSequence(1);
    fighter.input.buttons[3] = 1;
    fighter.Update();
    assert(fighter.spirit == 5 && fighter.sequence == 1);
    fighter.Update();
    assert(!fighter.spirit && fighter.sequence == 5);

    // Homing flight requires twenty ticks, then releases on tick 21.
    fighter.weather = Character::kNoWeather;
    fighter.spirit = 1000;
    fighter.SetAction(217);
    fighter.SetSequence(1);
    fighter.input.buttons[3] = 0;
    fighter.action_values[1] = 0;
    for (int i = 0; i < 20; ++i) {
        fighter.Update();
        assert(fighter.sequence == 1);
    }
    assert(fighter.spirit == 600 && fighter.recharge_delay == 60);
    fighter.Update();
    assert(fighter.sequence == 5 && fighter.spirit == 580);
}

void TestChainRecovery() {
    Setup setup(kYoumu);
    Youmu fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;

    // The level 3 shortcut skips two frames, level 1 only the second.
    for (int level = 0; level <= 3; ++level) {
        fighter.SetAction(540);
        fighter.skill_levels[2] = static_cast<char>(level);
        fighter.SetFrame(7);
        fighter.frame_time = 4;
        fighter.Update();
        assert(fighter.frame == (level >= 3 ? 10 : 8));
        if (level < 3) {
            fighter.frame_time = 4;
            fighter.Update();
            assert(fighter.frame == (level ? 10 : 9));
        }
    }
}

void TestCompanionTransitions() {
    Setup setup(kYoumu);
    Youmu fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;

    // Even after the first sequence, an airborne command can still land
    // before issuing a new order. The two variants recover differently.
    for (int id = 415; id <= 416; ++id) {
        fighter.SetAction(id);
        fighter.SetSequence(1);
        fighter.air_moves = 2;
        fighter.speed.y = -3;
        fighter.position.y = -1;
        fighter.Update();
        assert(fighter.sequence == (id == 415 ? 3 : 4));
        assert(!fighter.air_moves && !fighter.position.y && !fighter.speed.y);
        assert(!fighter.frame_time && !fighter.sequence_time);
    }
    for (int id = 510; id <= 511; ++id) {
        fighter.SetAction(id);
        fighter.skill_index = -1;
        fighter.Update();
        assert(fighter.skill_index == 8 && fighter.frame_time == 1);
    }
}

void TestDashSpells() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kYoumu);
    Youmu fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.auxiliary_textures.assign(4, 0);
    fighter.auxiliary_textures[3] = 222;

    // A block jumps straight to frame 9. A hit creates object 850 once.
    fighter.SetAction(600);
    fighter.echo_time = 5;
    fighter.collision = AttackObject::kBlocked;
    fighter.Update();
    assert(!fighter.echo_time && fighter.background_index == 3 && fighter.background_time == 2);
    assert(background.textures[0] == 222 && background.textures[1] == 222);
    assert(fighter.frame == 9 && !fighter.frame_time && fighter.speed.x == 25);
    assert(fighter.objects->Active().size() == 1);
    fighter.Update();
    assert(fighter.frame_time == 1 && fighter.speed.x == 24);

    fighter.SetAction(600);
    fighter.collision = AttackObject::kHitContact;
    fighter.Update();
    assert(fighter.objects->Active().size() == 2);
    assert(fighter.objects->Active().back()->action == 850);
    fighter.Update();
    assert(fighter.objects->Active().size() == 2);

    // The flurry switches to the next sequence on contact. Its first hit
    // clears the collision flag and resets the stretched sprite.
    fighter.SetAction(603);
    fighter.scale.x = 2;
    fighter.collision = AttackObject::kHitContact;
    fighter.Update();
    assert(fighter.objects->Active().back()->action == 853);
    assert(fighter.sequence == 1 && !fighter.frame_time && fighter.scale.x == 1);
    assert(fighter.collision == AttackObject::kNoContact);
    g_BackgroundManager = 0;
}

void TestStoryBarrage() {
    Setup setup(kYoumu);
    Youmu fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    const int previous = g_Difficulty;
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        fighter.SetAction(720);
        fighter.SetFrame(15);
        fighter.frame_time = 4;
        SeedRandom(1); // The first roll is 41, selecting the scattered pattern.
        fighter.Update();
        assert(fighter.sequence == 2 && !fighter.sequence_time);
        assert(fighter.action_data[1] == 10 && fighter.action_data[2] == 20);

        fighter.sequence_time = 59;
        fighter.Update();
        assert(fighter.action_data[0] == 0);
        fighter.Update();
        assert(fighter.action_data[0] == 1);
        const CharacterObject& shot = *fighter.objects->Active().back();
        assert(shot.action == 901 && shot.parameters[1] == 20 && shot.parameters[2] == 8);
        fighter.sequence_time = 70;
        fighter.action_data[0] = 20;
        fighter.Update();
        assert(fighter.action_data[0] == 20);
    }
    g_Difficulty = previous;
    fighter.SetAction(720);
    fighter.SetFrame(15);
    fighter.frame_time = 4;
    SeedRandom(5489); // The first roll is 81, keeping the targeted pattern.
    fighter.Update();
    assert(fighter.sequence == 1 && !fighter.action_data[1] && !fighter.action_data[2]);
}

} // namespace

int main() {
    // Deliberately synthetic sequences allow both ordinary frame advances
    // and sequence transitions without relying on a resource file.
    const int count = 16;
    CharacterPatternData patterns[count];
    for (int i = 0; i < count; ++i) {
        patterns[i].frames.resize(16);
        for (int j = 0; j < 16; ++j) {
            patterns[i].frames[j].duration = 5;
        }
        patterns[i].loop = false;
        patterns[i].previous = i ? &patterns[i - 1] : 0;
        patterns[i].next = i + 1 < count ? &patterns[i + 1] : 0;
    }
    for (int id = 0; id < 1000; ++id) {
        g_CommonCharacterPatterns[id] = patterns;
    }
    g_CommonCharacterTextures.push_back(111);
    SeedRandom(5489);
    TestYoumuTicks();
    TestMovement();
    TestFlightRelease();
    TestChainRecovery();
    TestCompanionTransitions();
    TestDashSpells();
    TestStoryBarrage();
    g_CommonCharacterPatterns.clear();
    g_CommonCharacterTextures.clear();
    return 0;
}
