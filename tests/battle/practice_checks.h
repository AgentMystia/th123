#pragma once

#include "game/match.h"
#include "game/state.h"
#include "input/controls.h"

namespace {

PlayerProfile* practice_profile;
int practice_assignments;

} // namespace

void AssignDevice(int player, bool exclusive) {
    assert(player == 1 && exclusive);
    ++practice_assignments;
}

CInputManager* PlayerInput(int player) {
    assert(player == 1);
    return practice_profile ? &practice_profile->input : NULL;
}

signed char PlayerDevice(int player) {
    assert(player == 1 && practice_profile);
    return kKeyboardDevice;
}

CardDeck* PlayerProfile::LoadDefaultDeck(CardDeck*, int) {
    assert(false);
    return NULL;
}

namespace {

void TestPracticeWeather(PracticeSettings& practice) {
    WeatherManager sky;
    Gauge hud;
    g_InfoManager = &hud;
    sky.current_sky = -1;
    sky.weather = Character::kNoWeather;
    sky.skies[g_StageId].resize(Character::kNoWeather + 1, -1);
    PatternData pattern;
    pattern.frames.resize(1);
    g_WeatherEffects[2] = 123;
    g_WeatherEffects[Character::kNoWeather] = 130;
    hud.effects.patterns[123] = hud.effects.patterns[125] = hud.effects.patterns[130] = &pattern;
    hud.effects.textures.push_back(222);
    int sounds = capture.sound_count;
    practice.weather = 3;
    practice.Update();
    assert(g_WeatherId == 2 && g_ForecastId == 2 && sky.weather == 2);
    assert(g_WeatherTimer == 999 && capture.sound == 53 && capture.sound_count == sounds + 1);
    assert(hud.effects.active.size() == 2 && hud.effects.active.back()->action == 125);
    g_WeatherTimer = 17;
    practice.Update();
    assert(g_WeatherTimer == 999 && hud.effects.active.size() == 2);
    assert(capture.sound_count == sounds + 1);

    practice.weather = 0;
    practice.Update();
    assert(g_WeatherId == Character::kNoWeather && !g_WeatherTimer);
    assert(hud.effects.active.size() == 3 && hud.effects.active.back()->action == 130);
    assert(capture.sound_count == sounds + 1);
    g_WeatherEffects.clear();
    g_VisibleWeather = g_ForecastId = 0;
    g_InfoManager = 0;
    g_WeatherManager = 0;
}

void TestPracticeUpdate() {
    PracticeSettings practice;
    practice.Reset();
    g_PracticeSettings = &practice;
    g_GameMode = kPracticeMode;
    g_WeatherTimer = 123;
    g_WeatherId = Character::kNoWeather;
    Fighter left, right;
    HudBattle battle(left, right);
    left.action = right.action = 0;
    left.max_hp = right.max_hp = 10000;
    left.hp = right.hp = 7000;
    left.max_spirit = left.spirit = 500;
    left.recharge_delay = left.rebuild_progress = 42;
    right.spirit = 900;
    right.recharge_delay = right.rebuild_progress = 43;
    practice.health = 3;
    practice.spirit_level = 2;
    practice.guard_style = practice.kStanding;
    practice.Update();
    assert(practice.guard && !g_WeatherTimer);
    assert(left.hp == 10000 && left.spirit == 1000 && left.max_spirit == 1000);
    assert(!left.recharge_delay && !left.rebuild_progress);
    assert(right.hp == 7000 && right.spirit == 400 && right.max_spirit == 400);
    assert(right.recharge_delay == 43 && !right.rebuild_progress);
    practice.guard_style = practice.kOff;
    practice.Update();
    assert(!practice.guard);
    practice.guard_style = practice.kAuto;
    practice.Update();
    assert(practice.guard);
    practice.guard = 0;
    practice.guard_style = practice.kCrouching;
    practice.Update();
    assert(practice.guard);

    practice.health = 10;
    right.spirit = 50;
    practice.Update();
    assert(right.hp == 1 && right.spirit == 50 && right.max_spirit == 400);

    practice.guard_style = practice.kAfterHit;
    practice.guard = 0;
    right.action = Character::kFirstHit;
    practice.health = 0;
    practice.Update();
    assert(practice.guard && right.hp == 1);
    right.action = Character::kFirstAttack;
    practice.Update();
    assert(practice.guard);
    right.action = Character::kFirstGuard;
    practice.Update();
    assert(!practice.guard);
    practice.guard = 1;
    right.action = 0;
    practice.Update();
    assert(!practice.guard && right.hp == 10000);

    // At the unlimited setting, player two can refresh player one's spirit
    // even while player one is in hitstun.
    left.action = Character::kFirstHit;
    left.hp = left.spirit = left.max_spirit = 3;
    left.recharge_delay = left.rebuild_progress = 4;
    right.rebuild_progress = 5;
    practice.spirit_level = 6;
    practice.Update();
    assert(left.hp == 3 && left.spirit == 1000 && left.max_spirit == 1000);
    assert(left.rebuild_progress == 4 && !left.recharge_delay);
    assert(right.spirit == 50 && right.max_spirit == 400 && !right.rebuild_progress);

    practice.stance = practice.kManual;
    practice.Update();
    assert(practice_assignments == 1 && !right.input_device);
    PlayerProfile& profile = *Profile(1);
    profile.keyboard = InputBindings();
    profile.keyboard.device = kKeyboardDevice;
    practice_profile = &profile;
    practice.Update();
    assert(practice_assignments == 2 && right.input_device == &profile.controller);
    assert(profile.selected_device == kKeyboardDevice);
    practice.Update();
    assert(practice_assignments == 2);
    practice.stance = practice.kNeutral;
    practice.Update();
    assert(!right.input_device);
    practice_profile = NULL;

    TestPracticeWeather(practice);

    g_GameMode = kVersusCpuMode;
    left.action = Character::kFirstAttack;
    left.spirit = right.spirit = 42;
    left.hp = right.hp = 43;
    g_WeatherTimer = 17;
    practice.Update();
    assert(g_WeatherTimer == 17 && left.hp == 43 && right.hp == 43);
    practice.freeze_weather = 1;
    g_WeatherTimer = 0;
    practice.Update();
    assert(g_WeatherTimer == 999 && left.hp == 43 && right.hp == 43);
    practice.health = 1;
    practice.Update();
    assert(left.hp == 10000 && left.spirit == 42);
    assert(right.hp == 10000 && right.spirit == 1000 && !right.recharge_delay);
    right.action = Character::kFirstHit;
    right.hp = 123;
    practice.Update();
    assert(right.hp == 123);
    g_GameMode = g_WeatherId = g_WeatherTimer = 0;
    g_PracticeSettings = NULL;
}

} // namespace
