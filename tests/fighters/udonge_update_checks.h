#pragma once

#include "core/random.h"

namespace {

void PrepareUdonge(Udonge& fighter) {
    Prepare(fighter);
    fighter.auxiliary_textures.assign(1, 0);
    fighter.direction = 1;
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.spirit = 1000;
    fighter.skill_chain_count = 0;
    fighter.card_gauge = 0;
    fighter.card_gain_scale = 1;
    fighter.recharge_delay = 0;
    fighter.hp = 8000;
}

void TestUdongeFall() {
    Setup setup(kUdonge);
    Udonge fighter(&setup);
    PrepareUdonge(fighter);
    // Action 306 finishes in 11, a separate animation sharing action 9's fall.
    fighter.SetAction(306);
    fighter.position.y = 100;
    BeforeNextSequence(fighter, 16);
    fighter.Update();
    assert(fighter.action == 11 && !fighter.frame_time);
    const short falls[] = { Character::kFalling, 11 };
    for (int i = 0; i < 2; ++i) {
        fighter.SetAction(falls[i]);
        fighter.airborne = false;
        fighter.position.y = 80;
        fighter.speed.y = fighter.gravity.y = 0;
        fighter.Update();
        assert(fighter.action == falls[i] && fighter.frame_time == 1);
        assert(fighter.gravity.y == 0.6f && fighter.speed.y == -0.6f);
        fighter.position.y = -1;
        fighter.Update();
        assert(fighter.action == Character::kLand);
        assert(!fighter.position.y && !fighter.speed.y);
    }

    // During 310 the contact timer advances twice. Its recovery checks the
    // current height, so crossing the floor in the next step is insufficient.
    fighter.SetAction(310);
    fighter.position.y = 1;
    fighter.SetSequence(1);
    fighter.sequence_time = 1;
    fighter.collision = AttackObject::kHitContact;
    fighter.action_data[0] = 4;
    fighter.Update();
    assert(fighter.collision == AttackObject::kNoContact && !fighter.action_data[0]);
    fighter.SetSequence(2);
    fighter.speed.y = -4;
    fighter.gravity.y = 0.5f;
    fighter.Update();
    assert(fighter.action == 310 && fighter.speed.y == -4.5f);
    fighter.position.y = -1;
    fighter.Update();
    assert(fighter.action == Character::kFalling && !fighter.speed.y && !fighter.gravity.y);
}

void TestUdongeImages() {
    Setup setup(kUdonge);
    Udonge fighter(&setup);
    PrepareUdonge(fighter);
    fighter.hit_stop = 1;
    fighter.image_spell_time = 3;
    fighter.fade_spell_time = 4;
    fighter.opacity = 180;
    fighter.opacity_scale = 1;
    fighter.Update();
    assert(fighter.center_x == 0 && fighter.center_y == 95);
    assert(fighter.image_spell_time == 2 && fighter.fade_spell_time == 3);
    assert(fighter.image_count == 2 && fighter.objects->Active().size() == 2);
    const CharacterObject& first = *fighter.objects->Active().front();
    const CharacterObject& last = *fighter.objects->Active().back();
    assert(first.action == 847 && first.parameters[1] == 200);
    assert(last.action == 847 && last.parameters[1] == -200);
    assert(fighter.opacity == 200 && !fighter.card_gain_scale);
    assert(!fighter.frame_time);
    fighter.time_stop = 1;
    fighter.Update();
    assert(fighter.image_spell_time == 2 && fighter.fade_spell_time == 3);
    assert(fighter.objects->Active().size() == 2);
    fighter.hp = 0;
    fighter.Update();
    assert(!fighter.image_spell_time && !fighter.fade_spell_time && !fighter.image_count);
}

void TestUdongeBolts() {
    Setup setup(kUdonge);
    Udonge fighter(&setup);
    Udonge target(&setup);
    PrepareUdonge(fighter);
    PrepareUdonge(target);
    fighter.opponent = &target;
    target.position.x = 800;
    fighter.SetAction(410);
    fighter.image_time = 4;
    fighter.skill_levels[6] = 3;
    BeforeNextFrame(fighter, 4);
    fighter.Update();
    assert(fighter.frame == 4 && !fighter.sequence);
    assert(fighter.spirit == 800 && fighter.recharge_delay == 60 && fighter.card_gauge == 50);
    assert(fighter.objects->Active().size() == 8);
    // Two image objects, then two poses each at the center, front and rear.
    assert(fighter.objects->Active().front()->action == 847);
    const CharacterObject& rear = *fighter.objects->Active().back();
    assert(rear.action == 801 && rear.position.x == 512 && rear.position.y == 95);
    assert(!rear.parameters[0] && rear.parameters[1] == 5 && rear.parameters[2] == 4);
    fighter.SetSequence(1);
    BeforeNextFrame(fighter, 2);
    fighter.Update();
    assert(fighter.objects->Active().size() == 26);
    const CharacterObject& fan = *fighter.objects->Active().back();
    assert(fan.action == 801 && fan.parameters[0] == -50 && fan.parameters[2] == 4);
}

void TestUdongeLowWave() {
    Setup setup(kUdonge);
    Udonge fighter(&setup);
    PrepareUdonge(fighter);
    fighter.SetAction(412);
    fighter.direction = -1;
    fighter.image_time = 2;
    fighter.image_spacing = 40;
    fighter.skill_levels[6] = 3;
    fighter.SetFrame(3);
    fighter.Update();
    assert(fighter.spirit == 800 && fighter.card_gauge == 50);
    const std::list<CharacterObject*>& active = fighter.objects->Active();
    assert(active.size() == 5);
    std::list<CharacterObject*>::const_iterator it = active.begin();
    assert((*it)->action == 847);
    ++it;
    assert((*it)->action == 847);
    ++it;
    const int offsets[3] = { 0, 40, -40 };
    for (int i = 0; i < 3; ++i, ++it) {
        const CharacterObject& wave = **it;
        assert(wave.action == 802 && wave.direction == -1);
        assert(wave.position.x == 640 - offsets[i]);
        assert(wave.parameters[0] == offsets[i] && wave.parameters[2] == (i ? 4 : 0));
    }
    for (short action = 410; action <= 411; ++action) {
        fighter.SetAction(action);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.action == Character::kIdle);
    }
}

void TestUdongeSpread() {
    Setup setup(kUdonge);
    Udonge fighter(&setup);
    PrepareUdonge(fighter);
    fighter.skill_levels[7] = 3;
    fighter.direction = -1;
    fighter.SetAction(566);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.objects->Active().size() == 2);
    const CharacterObject& spread = *fighter.objects->Active().front();
    // The spread uses world angles. The flash follows the caster.
    assert(spread.direction == 1 && fighter.objects->Active().back()->direction == -1);
    assert(spread.action == 826 && spread.parameters[0] == 45);
    assert(spread.parameters[2] == 1 && spread.parameters[3] == 2);
    assert(fighter.objects->Active().back()->parameters[2] == 5);
    assert(fighter.spirit == 800 && fighter.card_gauge == 50);
    // The first four steps are linear. The fifth begins slowing in the same tick.
    for (int i = 0; i < 4; ++i) {
        fighter.Update();
    }
    assert(fighter.action_values[0] == 160 && !fighter.action_data[0]);
    fighter.Update();
    assert(fighter.action_values[0] == 240 && fighter.action_values[1] == 32);
    assert(fighter.action_data[0] == 1);
    fighter.Update();
    assert(fighter.action_values[0] == 272 && fighter.action_values[1] == 24);
    assert(fighter.action_data[0] == 1);
    fighter.action_values[0] = 40;
    fighter.action_data[0] = 20;
    fighter.Update();
    assert(!fighter.action_values[0] && fighter.sequence == 1);
    fighter.Update();
    assert(fighter.sequence == 2 && !fighter.action_values[0]);
}

void TestUdongeImageDash() {
    Setup setup(kUdonge);
    Udonge fighter(&setup);
    PrepareUdonge(fighter);
    fighter.input.horizontal = -2;
    fighter.input.vertical = -3;
    fighter.SetAction(570);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.action_data[1] == -1 && fighter.action_data[2] == 1);
    assert(fighter.objects->Active().size() == 9);
    const CharacterObject& image = *fighter.objects->Active().front();
    assert(image.action == 826 && image.parameters[2] == 5);
#ifndef TH123_MATCH_RETAIL_LAYOUT
    assert(!image.parameters[0] && !image.parameters[1]);
#endif
    const CharacterObject& ring = *fighter.objects->Active().back();
    assert(ring.action == 827 && ring.parameters[0] == 315 && ring.parameters[2] == 1);
    fighter.skill_levels[11] = 2;
    fighter.action_values[0] = 250;
    fighter.action_values[1] = 1;
    fighter.action_data[0] = 4;
    fighter.action_data[1] = 1;
    fighter.action_data[2] = 0;
    fighter.Update();
    assert(fighter.sequence == 2 && !fighter.speed.x && !fighter.speed.y);
    assert(fighter.gravity.y == 0.5f && fighter.position.x == 891);
}

void TestUdongeSkillRelease() {
    Setup setup(kUdonge);
    Udonge fighter(&setup);
    PrepareUdonge(fighter);
    // 506 sets up the second pose without sending it. 505 sends both.
    fighter.SetAction(506);
    BeforeNextFrame(fighter, 4);
    fighter.Update();
    assert(fighter.objects->Active().size() == 1);
    const CharacterObject& rising = *fighter.objects->Active().front();
    assert(rising.action == 811 && rising.position.x == 708 && rising.position.y == 127);
    assert(!rising.parameters[2]);
    fighter.SetAction(505);
    BeforeNextFrame(fighter, 4);
    fighter.Update();
    assert(fighter.objects->Active().size() == 3);
    const CharacterObject& last = *fighter.objects->Active().back();
    assert(last.action == 811 && last.position.x == 712 && last.position.y == 95);
    assert(last.parameters[2] == 4);
    assert(fighter.spirit == 600 && fighter.card_gauge == 100);
    assert(fighter.recharge_delay == 120);
}

void TestUdongeCone() {
    Setup setup(kUdonge);
    Udonge fighter(&setup);
    Udonge target(&setup);
    PrepareUdonge(fighter);
    PrepareUdonge(target);
    fighter.opponent = &target;
    fighter.SetAction(525);
    fighter.cone_angle = 20;
    target.position.x = 800;
    fighter.SetSequence(2);
    fighter.Update();
    assert(fighter.objects->Active().size() == 2);
    const CharacterObject& burst = *fighter.objects->Active().back();
    assert(burst.action == 816 && burst.position.x == 800 && burst.position.y == 100);
    assert(burst.parameters[2] == 1);
    fighter.direction = -1;
    fighter.SetSequence(2);
    fighter.Update();
    assert(fighter.objects->Active().size() == 3);
    assert(fighter.objects->Active().back()->parameters[2] == 3);
    target.position.x = 480;
    fighter.SetSequence(2);
    fighter.Update();
    assert(fighter.objects->Active().size() == 5);

    // Both grounded and airborne versions use the stronger rate on C.
    for (short action = 525; action <= 528; ++action) {
        const bool airborne = action >= 527;
        const bool strong = action == 526 || action == 528;
        fighter.SetAction(action);
        fighter.position.y = airborne ? 300.0f : 0.0f;
        BeforeNextFrame(fighter, airborne ? 6 : 8);
        fighter.Update();
        assert(fighter.action_values[0] == (strong ? 1.4f : 0.8f));
        assert(!fighter.cone_angle && fighter.action_data[0] == 1);
        // The positive rate applies before clamping. Zero stops the sweep.
        fighter.action_values[0] = 0.25f;
        fighter.Update();
        assert(fighter.cone_angle == 0.25f);
        assert(fighter.action_values[0] == (strong ? 0.25f : 0.125f));
        fighter.action_values[0] = 0;
        fighter.Update();
        assert(fighter.cone_angle == 0.25f && !fighter.action_values[0]);
    }
    fighter.input.buttons[2] = 1;
    fighter.SetSequence(1);
    fighter.sequence_time = 180;
    fighter.Update();
    assert(fighter.sequence == 2 && !fighter.action_data[0]);
}

void TestUdongeRings() {
    Setup setup(kUdonge);
    Udonge fighter(&setup);
    PrepareUdonge(fighter);
    fighter.SetAction(602);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.objects->Active().size() == 18);
    const CharacterObject& first = *fighter.objects->Active().front();
    const CharacterObject& last = *fighter.objects->Active().back();
    assert(first.action == 852 && last.action == 852);
    assert(first.position.x == 740 && first.position.y == 130);
    assert(!first.parameters[0] && first.parameters[3] == 5);
    assert(last.parameters[0] == 360 && last.parameters[3] == 35);
    fighter.sequence_time = 30;
    fighter.Update();
    assert(fighter.sequence == 2 && !fighter.sequence_time);
    fighter.SetAction(652);
    fighter.SetSequence(1);
    fighter.sequence_time = 30;
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.gravity.y == 0.5f);
}

void TestUdongeBoost() {
    Setup setup(kUdonge);
    Udonge fighter(&setup);
    PrepareUdonge(fighter);
    fighter.boost_level = 2;
    fighter.SetAction(609);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.boost_level == 3 && !fighter.action_data[0]);
    fighter.sequence_time = 45;
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.boost_level == 3);
    fighter.SetAction(609);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.action_data[0] == 1);
    fighter.sequence_time = 45;
    fighter.Update();
    assert(!fighter.boost_level && fighter.sequence == 3);
    assert(fighter.speed.x == -30 && fighter.speed.y == 15 && fighter.gravity.y == 0.5f);
    const CharacterObject& burst = *fighter.objects->Active().back();
    assert(burst.action == 859 && burst.parameters[2] == 6);
}

void TestUdongeStory() {
    const int saved = g_Difficulty;
    const float speeds[] = { 2.5f, 2.5f, 2.75f, 3 };
    const float spreads[] = { 0.6f, 0.8f, 1.2f, 1.5f };
    const int decoys[] = { 2, 4, 5, 6 };
    for (int difficulty = 0; difficulty < 4; ++difficulty) {
        g_Difficulty = difficulty;
        Setup setup(kUdonge);
        Udonge fighter(&setup);
        PrepareUdonge(fighter);
        fighter.SetAction(710);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.objects->Active().size() == 2);
        assert(fighter.action_data[0] == 2 * difficulty + 1 && fighter.action_values[0] == 100);
        assert(fighter.objects->Active().front()->parameters[0] == 90);
        assert(fighter.objects->Active().back()->parameters[0] == -90);
        fighter.SetAction(725);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        const CharacterObject& field = *fighter.objects->Active().back();
        assert(field.action == 911 && field.parameters[0] == speeds[difficulty]);
        fighter.SetAction(726);
        BeforeNextFrame(fighter, 8);
        fighter.Update();
        assert(fighter.action_values[0] == spreads[difficulty]);
        fighter.Update();
        assert(fighter.cone_angle == spreads[difficulty]);
        fighter.action_values[0] = 0.25f;
        fighter.Update();
        assert(fighter.action_values[0] == 0.25f);

        fighter.SetAction(730);
        fighter.SetSequence(1);
        const size_t before = fighter.objects->Active().size();
        for (int i = 0; i < decoys[difficulty]; ++i) {
            fighter.sequence_time = 15 * i;
            fighter.Update();
            const CharacterObject& image = *fighter.objects->Active().back();
            assert(image.action == 920 && image.direction == (i % 2 ? -1 : 1));
            assert(image.parameters[3] == (i == fighter.action_data[1] ? 1 : 0));
        }
        assert(fighter.objects->Active().size() == before + decoys[difficulty]);
        fighter.opacity = 7;
        fighter.Update();
        assert(fighter.sequence == 2);
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    const int invalid[] = { -1, 4 };
    for (int i = 0; i < 2; ++i) {
        g_Difficulty = 0;
        Setup setup(kUdonge);
        Udonge fighter(&setup);
        PrepareUdonge(fighter);
        fighter.SetAction(730);
        fighter.SetSequence(1);
        g_Difficulty = invalid[i];
        fighter.Update();
        assert(!fighter.action_data[3] && fighter.objects->Active().empty());
    }
#endif
    g_Difficulty = saved;
}

void TestUdongeUpdate() {
    BackgroundManager background;
    BackgroundManager* previous = g_BackgroundManager;
    g_BackgroundManager = &background;
    TestUdongeFall();
    TestUdongeImages();
    TestUdongeBolts();
    TestUdongeLowWave();
    TestUdongeSpread();
    TestUdongeImageDash();
    TestUdongeSkillRelease();
    TestUdongeCone();
    TestUdongeRings();
    TestUdongeBoost();
    TestUdongeStory();
    g_BackgroundManager = previous;
}

} // namespace
