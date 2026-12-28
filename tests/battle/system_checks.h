#pragma once

#include "battle/system_effect.h"
#include "game/state.h"

template CHandleManagerEx<SystemEffectObject>::~CHandleManagerEx();

namespace {

void TestSystemEffects() {
    const char* path = "data/stand/cutin/sample.bmp";
    int before = capture.releases;
    SystemEffects effects;
    SystemEffectObjectBase* first = effects.Create(path, 0, 42, 13);
    assert(first->action == 0 && first->texture == 222 && first->sprite.texture == 222);
    assert(first->position.x == 42 && first->position.y == 13 && !first->channels.alpha);
    assert(capture.width == 321 && capture.height == 256);
    ResourceHandle first_handle = first->handle;
    SystemEffectObject* still = static_cast<SystemEffectObject*>(first);
    for (int i = 0; i < 85; ++i) {
        effects.ForEach(&SystemEffectObjectBase::Update);
    }
    // Reaching 255 exactly leaves the timer at zero for one more tick.
    assert(still->channels.alpha == 255 && !still->time);
    effects.ForEach(&SystemEffectObjectBase::Update);
    assert(still->time == 1);
    effects.Visit(&SystemEffectObjectBase::Render);
    assert(capture.translate_x == 42 && capture.translate_y == 13);
    still->time = 119;
    effects.ForEach(&SystemEffectObjectBase::Update);
    assert(still->channels.alpha == 252);
    still->channels.alpha = 3;
    effects.ForEach(&SystemEffectObjectBase::Update);
    assert(!still->channels.alpha && still->lifetime == 1);
    effects.ForEach(&SystemEffectObjectBase::Update);
    assert(effects.active.empty() && capture.releases == before + 1);

    SystemEffectObject* drift = static_cast<SystemEffectObject*>(effects.Create(path, 1, 0, 10));
    assert(drift->handle.parts.index == first_handle.parts.index);
    assert(drift->handle.parts.generation != first_handle.parts.generation);
    drift->Update();
    assert(drift->position.x == 0.2f && drift->channels.alpha == 10);
    drift->channels.alpha = 250;
    drift->Update();
    assert(drift->channels.alpha == 255 && drift->time == 1);
    drift->time = 119;
    drift->Update();
    assert(drift->channels.alpha == 250 && drift->position.y == 10);

    SystemEffectObject* held = static_cast<SystemEffectObject*>(effects.Create(path, 2, 1, 2));
    held->channels.alpha = 255;
    held->time = 119;
    effects.ForEach(&SystemEffectObjectBase::Update);
    assert(held->channels.alpha == 255 && held->time == 120);
    held->time = 179;
    effects.ForEach(&SystemEffectObjectBase::Update);
    assert(held->channels.alpha == 252 && held->position.x == 1);
    effects.ReleaseAll();
    assert(effects.active.empty() && capture.releases == before + 3);
}

void TestEffectSetup() {
    EffectObject effect;
    SeedRandom(123);
    float first = static_cast<float>(RandomU32() % 360);
    float second = static_cast<float>(RandomRange(360));
    SeedRandom(123);
    effect.action = 53;
    effect.InitializeAction();
    assert(effect.rotation.z == first);
    effect.action = 200;
    effect.InitializeAction();
    assert(effect.rotation.z == second);

    effect.action = 112;
    effect.InitializeAction();
    assert(effect.scale.x == 3 && effect.scale.y == 3);
    assert(effect.parameters[0] == 3 && !effect.parameters[1]);
    effect.action = 137;
    effect.InitializeAction();
    assert(effect.scale.x == 1 && effect.scale.y == 1);
    assert(effect.parameters[0] == 1 && !effect.parameters[1]);

    Fighter owner;
    effect.owner = &owner;
    effect.action = 125;
    owner.action = 214;
    owner.rotation.z = 25;
    for (short i = 1; i <= 4; ++i) {
        owner.sequence = i;
        effect.InitializeAction();
        assert(effect.rotation.z == (i < 3 ? 25 : 205));
    }
    effect.action = 300;
    effect.InitializeAction();
    assert(!effect.channels.alpha && effect.rotation.z == 10);
    for (short id = 302; id <= 303; ++id) {
        effect.action = id;
        effect.InitializeAction();
        float magnitude = id == 302 ? 60.0f : 50.0f;
        assert(effect.speed.x == static_cast<float>(Cos(effect.rotation.z) * magnitude));
        assert(effect.speed.y == static_cast<float>(Sin(effect.rotation.z) * -magnitude));
    }
}

void TestHitEffects() {
    PatternData pattern;
    pattern.frames.resize(1);
    pattern.frames[0].duration = 100;
    CEffectManager<EffectObject> effects;
    g_EffectManager = &effects;
    effects.textures.push_back(222);
    effects.patterns[7] = &pattern;
    for (int id = 100; id <= 103; ++id) {
        effects.patterns[id] = &pattern;
    }
    EffectObjectBase* center = effects.Create(7, 20, 40, -1, 1, 0);
    SeedRandom(91);
    effects.Update();
    // The active list is live. New entries get a tick within the same update.
    assert(effects.active.size() == 16 && center->sequence_time == 1);
    std::list<EffectObjectBase*>::iterator it = effects.active.begin();
    assert(*it++ == center && center->scale.x == 1.1f);
    for (int i = 0; i < 15; ++i, ++it) {
        EffectObjectBase* effect = *it;
        assert(effect->owner == center && effect->sequence_time == 1);
        assert(effect->direction == -1 && effect->layer == 1);
        if (!i) {
            assert(effect->action == 100 && effect->scale.x == 1.5f);
        } else if (i <= 8) {
            assert(effect->action == 101 && effect->channels.alpha == 235);
        } else {
            assert(effect->action == (i % 2 ? 102 : 103));
        }
    }
    effects.Update();
    assert(effects.active.size() == 16 && center->sequence_time == 2);
    effects.ClearObjects();
    g_EffectManager = 0;
}

void PrepareEffect(EffectObject& effect, short id) {
    effect.action = id;
    effect.lifetime = 1;
    effect.duration = 100;
    effect.frame = effect.frame_time = 0;
    effect.sequence_time = 0;
    effect.position.x = effect.position.y = 0;
    effect.speed.x = effect.speed.y = 0;
    effect.direction = 1;
    effect.channels.alpha = 255;
    effect.InitializeAction();
}

void TestWeatherParticles() {
    PatternData pattern;
    pattern.frames.resize(1);
    pattern.frames[0].duration = 100;
    CEffectManager<EffectObject> effects;
    g_EffectManager = &effects;
    effects.textures.push_back(222);
    effects.patterns[202] = &pattern;
    EffectObject effect;
    SeedRandom(19);
    for (short id = 200; id <= 201; ++id) {
        const int step = id == 200 ? 40 : 5;
        const int before[] = { 500, 998, 500, 3 };
        const int after[] = { 500 + step, 999, 500 - step, 1 };
        for (int i = 0; i < 4; ++i) {
            PrepareEffect(effect, id);
            effect.position.y = 100;
            effect.sequence_time = 60;
            effect.channels.alpha = 15;
            g_WeatherId = i < 2 ? Character::kNoWeather : 1;
            g_WeatherTimer = static_cast<short>(before[i]);
            effect.Update();
            assert(effect.sequence_time == 61 && effect.channels.alpha == 15);
            effect.Update();
            assert(!effect.channels.alpha && effect.lifetime == 1);
            assert(g_WeatherTimer == before[i]);
            effect.Update();
            assert(!effect.lifetime && capture.sound == 26);
            assert(g_WeatherTimer == after[i]);
        }
    }
    effects.ClearObjects();
    g_EffectManager = 0;
}

void TestLimitEffect() {
    Fighter owner;
    owner.owner = &owner;
    owner.limit = 100;
    owner.action = 0;
    owner.position.x = 80;
    owner.position.y = 20;
    owner.story_immunity = 0;
    EffectObject ring;
    PrepareEffect(ring, 112);
    ring.owner = &owner;
    float angle = ring.rotation.z;
    ring.Update();
    assert(!ring.frame && ring.frame_time == 1);
    assert(ring.position.x == 80 && ring.position.y == 120);
    assert(ring.rotation.z == angle - 1);
    owner.limit = 90;
    ring.Update();
    assert(ring.frame == 1 && !ring.frame_time && ring.sequence_time == 1);
    ring.Update();
    assert(ring.channels.alpha == 235 && ring.channels.blue == 255);
    ring.Detach(&owner);
    ring.Update();
    assert(!ring.lifetime && ring.sequence_time == 2);
}

void TestRoundSignal() {
    Fighter player, opponent;
    HudBattle battle(player, opponent);
    PatternData pattern;
    Gauge hud;
    g_InfoManager = &hud;
    pattern.frames.resize(1);
    hud.effects.textures.push_back(222);
    pattern.frames[0].duration = 300;
    hud.effects.patterns[10] = &pattern;
    hud.effects.patterns[15] = &pattern;
    hud.effects.patterns[20] = &pattern;
    hud.effects.patterns[21] = &pattern;
    InfoEffectObject intro;
    intro.SetFightReady(0);
    intro.CreateHudEffect(10, 320, 240, 1, 1);
    for (int i = 0; i < 90; ++i) {
        hud.effects.Update();
    }
    assert(hud.effects.active.size() == 2 && !battle.fight_ready);
    assert(hud.effects.active.front()->action == 10);
    assert(hud.effects.active.back()->action == 20);
    assert(hud.effects.active.back()->position.y == 240);
    hud.effects.Update();
    assert(hud.effects.active.size() == 2);
    EffectObjectBase* message = hud.effects.active.front();
    assert(message->action == 15 && message->sequence_time == 1);
    assert(hud.effects.active.back()->action == 21);
    for (int i = 1; i < 30; ++i) {
        hud.effects.Update();
    }
    assert(!battle.fight_ready && message->sequence_time == 30);
    hud.effects.Update();
    assert(battle.fight_ready == 1 && message->channels.alpha == 240);
    assert(hud.effects.active.size() == 1);
    for (int i = 0; i < 17; ++i) {
        hud.effects.Update();
    }
    assert(hud.effects.active.empty());
}

void TestWeatherHud() {
    PatternData pattern;
    pattern.frames.resize(1);
    pattern.frames[0].duration = 300;
    Gauge hud;
    g_InfoManager = &hud;
    hud.effects.textures.push_back(222);
    for (int weather = 0; weather <= 22; ++weather) {
        for (int slot = 0; slot <= 5; ++slot) {
            hud.effects.patterns[100 + weather * 10 + slot] = &pattern;
        }
    }
    g_GameMode = 0;
    g_VisibleWeather = g_WeatherId = 0;
    hud.CreateEffect(100, 12, 18, 1, 1);
    hud.effects.Update();
    assert(hud.effects.active.size() == 3 && hud.effects.active.front()->channels.alpha == 10);
    assert(hud.effects.active.back()->action == 101 && hud.effects.active.back()->layer == 2);
    hud.effects.ClearObjects();

    g_GameMode = 1;
    g_WeatherId = 1;
    hud.CreateEffect(100, 12, 18, 1, 1);
    hud.effects.Update();
    assert(hud.effects.active.size() == 4);
    std::list<EffectObjectBase*>::iterator it = hud.effects.active.begin();
    EffectObjectBase* base = *it++;
    EffectObjectBase* mark = *it++;
    EffectObjectBase* title = *it++;
    assert(mark->action == 103 && mark->position.y == 8);
    assert(title->action == 105 && title->position.x == 320 && title->position.y == 120);
    assert(title->channels.alpha == 10 && title->scale.x == 4.75f);
    g_VisibleWeather = 1;
    hud.effects.Update();
    assert(base->channels.alpha == 20 && mark->channels.alpha == 20);
    hud.effects.Update();
    assert(base->channels.alpha == 10 && hud.effects.active.size() == 2);
    hud.effects.ClearObjects();

    g_VisibleWeather = g_ForecastId = Character::kNoWeather;
    hud.CreateEffect(320, 25, 90, 1, 1);
    hud.effects.Update();
    assert(hud.effects.active.size() == 1);
    mark = hud.effects.active.front();
    assert(mark->action == 323 && mark->channels.alpha == 15);
    g_ForecastId = 0;
    hud.effects.Update();
    assert(hud.effects.active.empty());
    g_GameMode = g_WeatherId = g_VisibleWeather = 0;
    g_InfoManager = 0;
}

void TestTrackSlide() {
    InfoEffectObject label;
    label.action = 900;
    label.frame_time = 0;
    label.duration = 300;
    label.sequence_time = 0;
    label.InitializeAction();
    label.Update();
    assert(label.position.x == 1120 && label.frame_time == 1);
    label.frame_time = 150;
    label.Update();
    assert(label.channels.alpha == 255);
    label.Update();
    assert(label.channels.alpha == 250);
    for (int i = 0; i < 50; ++i) {
        label.Update();
    }
    assert(!label.lifetime && !label.channels.alpha);
}

} // namespace
