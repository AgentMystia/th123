#pragma once
#include "core/math.h"

namespace {

void PrepareUtsuho(Utsuho& fighter) {
    Prepare(fighter);
    fighter.auxiliary_textures.assign(3, 0);
    fighter.objects->ClearObjects();
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.direction = 1;
    fighter.hp = fighter.max_hp;
    fighter.spirit = 1000;
    fighter.skill_chain_count = 0;
    fighter.card_gauge = 0;
    fighter.card_gain_scale = 1;
    fighter.guard_lock = 0;
    fighter.recharge_delay = 0;
    std::memset(fighter.skill_levels, 0, sizeof(fighter.skill_levels));
}

void TestUtsuhoTimers() {
    Setup setup(kUtsuho);
    Utsuho fighter(&setup);
    Utsuho target(&setup);
    PrepareUtsuho(fighter);
    PrepareUtsuho(target);
    fighter.opponent = &target;

    // Hit stop freezes animation while the background and guard timer keep moving.
    fighter.hit_stop = 1;
    fighter.background_offset = 254.75f;
    fighter.barrier_time = 3;
    fighter.glow_intensity = 185;
    fighter.render_mode = kNormal;
    fighter.Update();
    assert(!fighter.frame_time && !fighter.sequence_time);
    assert(fighter.center_x == 0 && fighter.center_y == 106);
    assert(fighter.background_offset == 255 && fighter.barrier_time == 2);
    assert(fighter.guard_lock == 2 && fighter.render_mode == kColor);
    assert(!fighter.mode_color.blue && fighter.mode_color.green == 185 &&
           fighter.mode_color.red == 185);
    fighter.Update();
    assert(fighter.background_offset == 0.25f && fighter.barrier_time == 1);
    target.time_stop = 1;
    fighter.hit_stop = 0;
    fighter.glow_intensity = 0;
    fighter.Update();
    assert(!fighter.frame_time && fighter.background_offset == 0.25f);
    assert(!fighter.barrier_time && !fighter.guard_lock && fighter.render_mode == kNormal);

    // A new spell, the initial frame of 616, or a KO removes the pending effect.
    fighter.SetAction(608);
    fighter.barrier_time = 42;
    fighter.Update();
    assert(!fighter.barrier_time && !fighter.guard_lock);
    fighter.SetAction(616);
    fighter.barrier_time = 42;
    fighter.Update();
    assert(!fighter.barrier_time && !fighter.guard_lock);
    fighter.SetSequence(1);
    fighter.barrier_time = 42;
    fighter.Update();
    assert(fighter.barrier_time == 41 && fighter.guard_lock == 2);
    target.hp = 0;
    fighter.Update();
    assert(!fighter.barrier_time && !fighter.guard_lock);
}

void TestUtsuhoMovement() {
    EffectTrace effects;
    Setup setup(kUtsuho);
    Utsuho fighter(&setup);
    PrepareUtsuho(fighter);
    fighter.preserve_speed = true;
    fighter.speed.x = 0;
    fighter.Update();
    assert(!fighter.preserve_speed && fighter.frame_time == 1);

    // The extra half-step of braking in the back dash applies only in the air.
    fighter.SetAction(201);
    fighter.SetSequence(1);
    fighter.sequence_time = 1;
    fighter.speed.x = -15;
    fighter.speed.y = 1;
    fighter.gravity.y = 0.25f;
    fighter.Update();
    assert(fighter.speed.x == -15 && fighter.speed.y == 0.75f);
    fighter.position.y = 150;
    fighter.Update();
    assert(fighter.speed.x == -14.5f && fighter.speed.y == 0.5f);
    fighter.position.y = 0;
    fighter.speed.y = -1;
    fighter.Update();
    assert(fighter.sequence == 3 && !fighter.speed.y && !fighter.gravity.y);

    fighter.SetAction(208);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.sequence == 1 && fighter.speed.y == 17.5f && fighter.gravity.y == 0.4f);
    fighter.speed.y = -2;
    fighter.Update();
    assert(fighter.action == Character::kLand && !fighter.speed.x && !fighter.speed.y);
}

void TestUtsuhoShotsAndSkills() {
    Setup setup(kUtsuho);
    Utsuho fighter(&setup);
    PrepareUtsuho(fighter);
    const std::list<CharacterObject*>& objects = fighter.objects->Active();

    fighter.SetAction(400);
    BeforeNextFrame(fighter, 1);
    fighter.Update();
    assert(objects.size() == 1 && objects.back()->action == 800);
    assert(objects.back()->parameters[2] == 5 && !fighter.release_light_shot);
    BeforeNextFrame(fighter, 7);
    fighter.Update();
    assert(fighter.release_light_shot && fighter.collision == AttackObject::kHitContact);
    assert(fighter.spirit == 800 && fighter.recharge_delay == 45);
    assert(fighter.card_gauge == 30);

    fighter.objects->ClearObjects();
    fighter.direction = -1;
    fighter.skill_levels[0] = 4;
    fighter.SetAction(501);
    BeforeNextFrame(fighter, 5);
    fighter.Update();
    assert(fighter.spirit == 600 && fighter.card_gauge == 80);
    assert(objects.size() == 3);
    std::list<CharacterObject*>::const_iterator it = objects.begin();
    const CharacterObject& first = **it++;
    const CharacterObject& second = **it++;
    const CharacterObject& base = **it++;
    assert(first.action == 810 && first.position.x == 360 && first.position.y == 100);
    assert(first.parameters[0] == 0 && first.parameters[1] == 280);
    assert(first.parameters[2] == 5 && first.parameters[3] == 240);
    assert(second.position.x == 920 && second.parameters[0] == 180);
    assert(base.position.x == 640 && !base.position.y && base.layer == -1);
    BeforeNextFrame(fighter, 7);
    fighter.Update();
    assert(objects.size() == 4 && objects.back()->parameters[2] == 6);
    assert(objects.back()->position.x == 633 && objects.back()->position.y == 140);

    // The air rush scales the sprite vertically, preserving the vertical speed.
    fighter.SetAction(507);
    fighter.SetSequence(3);
    fighter.position.y = 150;
    fighter.speed.x = 10;
    fighter.speed.y = 5;
    fighter.gravity.y = 0;
    fighter.scale.y = 1;
    fighter.Update();
    assert(fighter.speed.x == 9.8f && fighter.speed.y == 5 && fighter.scale.y == 0.98f);

    fighter.objects->ClearObjects();
    fighter.SetAction(572);
    fighter.position.y = 150;
    BeforeNextFrame(fighter, 1);
    fighter.Update();
    assert(objects.size() == 1 && objects.back()->action == 827);
    assert(objects.back()->parameters[2] == 4 && objects.back()->layer == 1);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(objects.size() == 2 && objects.back()->parameters[2] == 0);
    assert(fighter.spirit == 400 && fighter.recharge_delay == 120);
    assert(fighter.card_gauge == 110 && fighter.collision == AttackObject::kHitContact);
    fighter.position.y = 0;
    fighter.speed.y = -1;
    fighter.Update();
    assert(fighter.sequence == 4 && !fighter.speed.y && !fighter.sequence_time);
}

void TestUtsuhoPillars() {
    Setup setup(kUtsuho);
    Utsuho fighter(&setup);
    PrepareUtsuho(fighter);
    EffectTrace effects;
    const std::list<CharacterObject*>& shots = fighter.objects->Active();

    for (int action = 520; action <= 523; ++action) {
        const bool air = action >= 522;
        const int button = action % 2 + 1;
        fighter.objects->ClearObjects();
        fighter.SetAction(action);
        fighter.position.y = air ? 160.0f : 0.0f;
        fighter.input.buttons[button] = 1;
        fighter.charging = 1;
        BeforeNextFrame(fighter, 5);
        fighter.Update();
        assert(fighter.sequence == 4 && !fighter.sequence_time);
        assert(effects.last_id == 62 && effects.last_y == (air ? 470 : 300));
        assert(shots.empty());

        fighter.input.buttons[button] = 0;
        BeforeNextSequence(fighter, 5);
        fighter.Update();
        assert(!fighter.charging && shots.size() == 1);
        assert(shots.front()->action == 815 && shots.front()->parameters[2] == 5);
        assert(shots.front()->position.y == (air ? 306 : 136));
        fighter.Update();
        assert(fighter.collision == AttackObject::kHitContact && shots.size() == 1);
    }
    assert(fighter.card_gauge == 200 && fighter.spirit == 200);
}

void TestUtsuhoLandings() {
    Setup setup(kUtsuho);
    Utsuho fighter(&setup);
    PrepareUtsuho(fighter);

    // The wall rush can land even before the active sequence. Jet flight can only
    // land during recovery. Both stop on the ground without advancing the new action.
    const int actions[] = {505, 506, 507, 508, 560, 561, 562, 563};
    for (unsigned i = 0; i < sizeof(actions) / sizeof(*actions); ++i) {
        fighter.SetAction(actions[i]);
        if (actions[i] >= 560) {
            fighter.SetSequence(3);
        }
        fighter.speed.x = 3;
        fighter.speed.y = -2;
        fighter.position.y = -1;
        fighter.Update();
        assert(fighter.action == Character::kLand && !fighter.sequence_time);
        assert(!fighter.position.y && !fighter.speed.x && !fighter.speed.y);
    }

    fighter.SetAction(570);
    BeforeNextFrame(fighter, 1);
    fighter.Update();
    const std::list<CharacterObject*>& shots = fighter.objects->Active();
    assert(shots.size() == 1 && shots.front()->action == 827);
    assert(shots.front()->parameters[2] == 4);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(shots.size() == 2 && shots.back()->parameters[2] == 0);
    assert(fighter.spirit == 800 && fighter.recharge_delay == 60);

    fighter.SetAction(573);
    fighter.position.y = 200;
    BeforeNextSequence(fighter, 3);
    fighter.Update();
    assert(fighter.action == Character::kFalling && !fighter.sequence_time);
}

void TestUtsuhoSpells() {
    Setup setup(kUtsuho);
    Utsuho fighter(&setup);
    PrepareUtsuho(fighter);
    const std::list<CharacterObject*>& objects = fighter.objects->Active();
    EffectTrace effects;
    const int saved_weather = g_WeatherId;
    g_WeatherId = 3;

    fighter.SetAction(600);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    effects.Check(fighter, 115, 643, 120, 1);
    assert(fighter.pending_time_stop == 60 && fighter.background_time == 2);
    assert(objects.size() == 13 && objects.front()->action == 970);
    assert(objects.front()->parameters[3] == 60 && objects.back()->parameters[3] == 120);
    fighter.SetSequence(2);
    BeforeNextFrame(fighter, 1);
    fighter.Update();
    assert(objects.size() == 15 && objects.back()->action == 850);
    assert(objects.back()->parameters[2] == 6 && objects.back()->position.x == 663);

    fighter.objects->ClearObjects();
    fighter.SetAction(609);
    BeforeNextFrame(fighter, 2);
    fighter.Update();
    assert(fighter.speed.y == 13.5f && fighter.gravity.y == 0.3f);
    assert(objects.size() == 15);
    unsigned i = 0;
    for (std::list<CharacterObject*>::const_iterator it = objects.begin();
         it != objects.end(); ++it, ++i) {
        const CharacterObject& shard = **it;
        assert(shard.action == 859 && shard.parameters[2] == 3);
        const float angle = shard.parameters[0];
        assert(angle >= i * 24 && angle < i * 24 + 10);
        assert(shard.parameters[1] >= 12.5f && shard.parameters[1] <= 15.5f);
        assert(shard.layer == (Sin(-angle) > 0 ? -1 : 1));
    }

    fighter.objects->ClearObjects();
    fighter.SetAction(616);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.barrier_time == 600 && objects.size() == 1);
    assert(objects.back()->action == 866 && objects.back()->parameters[1] == 25);
    fighter.Update();
    assert(fighter.barrier_time == 600 && fighter.guard_lock == 2);
    fighter.SetAction(Character::kIdle);
    fighter.Update();
    assert(fighter.barrier_time == 599 && fighter.guard_lock == 2);
    g_WeatherId = saved_weather;
}

void TestUtsuhoStory() {
    Setup setup(kUtsuho);
    Utsuho fighter(&setup);
    Utsuho target(&setup);
    PrepareUtsuho(fighter);
    PrepareUtsuho(target);
    fighter.opponent = &target;
    const std::list<CharacterObject*>& objects = fighter.objects->Active();
    const int saved_difficulty = g_Difficulty;

    const int ring_count[] = {4, 6, 6, 8};
    const int burst_count[] = {0, 10, 30, 60};
    for (int i = 0; i < 4; ++i) {
        fighter.objects->ClearObjects();
        g_Difficulty = i;
        fighter.SetAction(710);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.action_data[0] == 180 && fighter.action_data[1] == 120);
        assert(fighter.action_values[0] == ring_count[i]);
        assert(fighter.action_values[2] == burst_count[i]);
        assert(objects.size() == 1 && objects.front()->action == 900);
        fighter.objects->ClearObjects();
        fighter.Update();
        assert(objects.size() == 1 + 2 * ring_count[i]);
        assert(objects.front()->action == 970 && objects.back()->action == 900);
        assert(objects.back()->parameters[2] == 5 && objects.back()->parameters[3] == -3);

        fighter.SetSequence(3);
        fighter.sequence_time = 121;
        fighter.objects->ClearObjects();
        fighter.Update();
        assert(objects.size() == burst_count[i] && fighter.sequence == 4);
    }
    g_Difficulty = saved_difficulty;

    fighter.objects->ClearObjects();
    fighter.SetAction(770);
    fighter.hp = 1;
    fighter.accumulated_damage = 900;
    BeforeNextFrame(fighter, 5);
    fighter.Update();
    assert(fighter.hp == fighter.max_hp && !fighter.accumulated_damage);
    assert(fighter.story_armor_state == 1 && fighter.story_armor_icon == 1);
    assert(fighter.background_index == 0 && fighter.background_time == -1);
    assert(objects.size() == 15 && objects.front()->action == 1201);
    assert(objects.back()->action == 970 && objects.back()->parameters[2] == 6);

    // The break countdown starts on the same tick, even with the opponent's time stop.
    EffectTrace effects;
    target.time_stop = 1;
    fighter.control_mode = Character::kStoryOpponent;
    fighter.hand.resize(1);
    fighter.cards = 1;
    fighter.hand[0].id = 13;
    fighter.Update();
    assert(fighter.guard_lock == 2 && fighter.defense_scale == 0.25f);
    assert(fighter.damage_accumulation_scale == 1 && !fighter.stagger_scale);
    fighter.accumulated_damage = fighter.max_hp;
    fighter.Update();
    assert(fighter.action == Character::kLastHit && fighter.story_armor_state == 2);
    assert(fighter.break_time == 299 && fighter.break_duration == 300);
    assert(fighter.defense_scale == 1 && fighter.recovery_delay == 6000);
    assert(effects.calls && effects.last_id == 53);
    fighter.break_time = 1;
    fighter.Update();
    assert(!fighter.break_time && !fighter.accumulated_damage && !fighter.guard_lock);
    assert(fighter.story_armor_state == 1 && objects.back()->action == 1201);
}

void TestUtsuhoUpdate() {
    BackgroundManager background;
    BackgroundManager* const saved_background = g_BackgroundManager;
    g_BackgroundManager = &background;
    TestUtsuhoTimers();
    TestUtsuhoMovement();
    TestUtsuhoShotsAndSkills();
    TestUtsuhoPillars();
    TestUtsuhoLandings();
    TestUtsuhoSpells();
    TestUtsuhoStory();
    g_BackgroundManager = saved_background;
}

} // namespace
