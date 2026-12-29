#pragma once

#include "../battle/manager_stub.h"
#include "battle/hud.h"
#include "game/mode.h"
#include "input/profile.h"
#include "sound/track.h"

#include "../support/hud_design.h"

namespace {

class HudBattle : public ManagerStub<CBattleManagerBase> {
public:
    HudBattle(Fighter& left, Fighter& right) {
        g_BattleManager = this;
        players[0] = &left;
        players[1] = &right;
        for (int i = 0; i < 2; ++i) {
            players[i]->player_index = static_cast<char>(i);
            players[i]->control_mode = Character::kPractice;
            players[i]->hide_cards = false;
            players[i]->round_score = 0;
            players[i]->combo_hits = 0;
            players[i]->combo_flags = 0;
        }
    }

    virtual ~HudBattle() {
        g_BattleManager = 0;
        g_InfoManager = 0;
    }

    virtual void Load(MatchSetup*) {
        assert(false);
    }
};

} // namespace

CBattleManagerBase* g_BattleManager;
std::map<unsigned int, short> g_TrackLabels;

unsigned int CurrentTrackKey() { return 12; }
PlayerProfile* Profile(int) { assert(false); return 0; }

namespace {

void TestComboDisplay() {
    Fighter fighter;
    ComboLayout layout;
    layout.Load();
    ComboDisplay display;
    display.Initialize(&layout, &fighter);
    display.Reset();
    fighter.combo_hits = 1;
    fighter.combo_flags = 0;
    display.Update();
    assert(!display.time && display.labels.empty());
    fighter.combo_hits = 2;
    fighter.combo_flags = 1;
    display.Update();
    assert(display.time == 179 && display.slide_time == 9);
    assert(display.labels.size() == 1 && display.labels[0].index == 0);
    assert(display.labels[0].offset < 0);

    // An increase from 1 to 4 appends labels 0 and 1 (the bits of 4 - 1).
    fighter.combo_flags = 4;
    fighter.combo_hits = 101;
    fighter.combo_damage = 1800;
    fighter.combo_rate = 0.75f;
    fighter.combo_limit = 63;
    display.Update();
    assert(display.labels.size() == 3);
    assert(display.labels[1].index == 0 && display.labels[2].index == 1);
    display.time = 15;
    hud_draw_count = 0;
    display.Render();
    assert(hud_draw_count == 1 && hud_draws[0].x == -display.offset);
    assert(combo_color == 0x7fffffff);
    assert(layout.hits == 99 && layout.damage == 1800 && layout.rate == 75 && layout.limit == 63);
    assert(layout.labels[0] == layout.design.by_id[2103]);
    assert(layout.labels[0]->offset.y == 12 && layout.labels[1]->offset.y == 24);
    assert(layout.labels[1]->visible && !layout.labels[2]->visible);
    CDesignNumber* hits;
    layout.design.Find(hits, 1000);
    assert(hits->visible && hits->number.value->Integer() == 99);
    display.Reset();
    assert(display.labels.empty() && !display.time && !display.flags);
    layout.Clear();
    assert(layout.design.objects.empty());
}

void TestPlayerHud() {
    Fighter left, right;
    HudBattle battle(left, right);
    PatternData pattern;
    pattern.frames.resize(1);
    pattern.frames[0].duration = 300;
    CInfoManager info;
    assert(g_InfoManager == &info);
    left.hp = 5000;
    left.previous_hp = 9000;
    info.Initialize();
    info.combos[0].Reset();
    info.combos[1].Reset();
    assert(info.gauges[1].player == &right);
    assert(info.portraits[0] == &left.portrait);
    PlayerGauge& gauge = info.gauges[0];
    assert(gauge.hp == 5000 && gauge.health->gage.value->Fraction() == 0.5f);
    assert(gauge.previous_hp == 9000 && !gauge.markers[0]->visible);

    left.hp = 6000;
    left.previous_hp = 6000;
    left.spirit = 300;
    left.max_spirit = 800;
    left.round_score = 2;
    left.deck.pile.push_back(10);
    left.deck.pile.push_back(11);
    left.card_gauge = 250;
    g_WeatherTimer = 125;
    g_WeatherId = Character::kNoWeather;
    info.Update();
    assert(info.time == 1 && info.weather_time == 12.5f);
    assert(info.weather_clock[0]->number.value->Floating() == 12.5f);
    assert(info.weather_clock[0]->visible && !info.weather_clock[1]->visible);
    assert(gauge.hp == 5083 && gauge.previous_hp == 8917);
    assert(gauge.markers[1]->visible && !gauge.markers[2]->visible);
    assert(!gauge.spirit[0]->visible && gauge.full_orbs[0]->visible);
    assert(gauge.spirit[1]->visible && gauge.spirit[1]->gage.value->Fraction() == 0.5f);
    assert(!gauge.orbs[4]->visible && gauge.broken_orbs[4]->visible);
    assert(!gauge.rebuilding[3]->visible && gauge.rebuilding[4]->visible);
    assert(gauge.card_gauges[0]->visible && !gauge.card_gauges[1]->visible);
    assert(gauge.card_gauges[0]->gage.value->Fraction() == 0.5f);
    assert(gauge.reserve_frames[1]->visible && !gauge.reserve_frames[2]->visible);

    g_WeatherId = Character::kCheaperCards;
    info.Update();
    assert(info.weather_clock[1]->visible && !info.weather_clock[0]->visible);
    hud_draw_count = 0;
    info.Render();
    assert(hud_draw_count == 3 && hud_draws[0].stop_id == 26);
    assert(hud_draws[0].design == &info.upper && hud_draws[1].design == &info.lower);
    assert(hud_draws[2].design == &info.upper && hud_draws[2].stop_id == -1);

    info.effects.textures.push_back(222);
    info.effects.patterns[1] = &pattern;
    info.effects.patterns[32] = &pattern;
    info.effects.patterns[33] = &pattern;
    right.hand.resize(2);
    right.hand[0].cost = 3;
    right.cards = 2;
    PlayerGauge& other = info.gauges[1];
    other.Update();
    assert(other.cost_frames[1]->visible && info.effects.active.empty());
    right.weather = Character::kCheaperCards;
    other.Update();
    assert(info.effects.active.size() == 2 && other.card_effects[0]->action == 32);
    assert(other.card_effects[1]->action == 33 && other.card_effects[1]->direction == -1);
    assert(other.card_effects[0]->position.x == other.card_gauges[0]->position.x);
    assert(other.card_width == 64 && other.card_scale == 0.5f);
    other.DrawCards(5);
    assert(capture.translate_x == other.card_gauges[0]->position.x - 64);
    assert(capture.translate_y == other.card_gauges[0]->position.y + 5);
    assert(right.hand[1].sprite.transform.scale.x == 0.5f);
    right.hide_cards = true;
    info.Update();
    assert(other.card_backs[4]->visible && !other.reserve_frames[0]->visible);
    assert(info.effects.active.empty() && !other.card_effects[0] && !other.card_effects[1]);
    info.CreateSpiritEffect(CInfoManagerBase::kBreakOrb, 1, 2);
    EffectObjectBase* effect = info.effects.active.front();
    assert(effect->action == 1 && effect->layer == 1 && effect->direction == -1);
    assert(effect->position.x == other.orbs[2]->position.x);
    info.CreateCenteredEffect(1);
    effect = info.effects.active.back();
    assert(effect->position.x == 320 && effect->position.y == 240 && !effect->layer);
    info.ShowTrackLabel(80);
    assert(info.effects.active.size() == 2);
    g_TrackLabels[12] = 1;
    info.ShowTrackLabel(80);
    effect = info.effects.active.back();
    assert(effect->position.x == 2000 && effect->position.y == 80);
    g_TrackLabels.clear();
    g_WeatherId = 0;
}

void TestStoryHud() {
    Fighter left, boss, replacement;
    HudBattle battle(left, boss);
    CInfoManagerStory info;
    info.Initialize();
    info.combos[0].Reset();
    info.combos[1].Reset();
    assert(info.slide_time == 30 && !info.opponent.alpha);
    boss.story_duration = 600;
    boss.story_time = 540;
    info.Update();
    assert(!info.opponent.alpha && info.opponent.seconds == 9);
    boss.story_time = 539;
    info.Update();
    assert(info.opponent.alpha == 15 && info.opponent.clock[0]->visible);
    assert(info.opponent.backdrop[0]->visible);

    // A new phase changes the HP range without replacing the actor or hiding the clock.
    const float seconds = info.opponent.seconds;
    boss.max_hp = 4000;
    boss.hp = 2000;
    boss.previous_hp = 3000;
    info.BindOpponent();
    assert(info.opponent.health->gage.value->Fraction() == 0.5f);
    assert(info.opponent.damage->gage.value->Fraction() == 0.75f);
    assert(info.opponent.seconds == seconds && info.opponent.alpha == 15);
    assert(info.opponent.clock[0]->visible && info.opponent.backdrop[0]->visible);

    boss.story_time = -1;
    info.Update();
    assert(!info.opponent.alpha && !info.opponent.clock[0]->visible);
    assert(!info.opponent.backdrop[0]->visible);
    hud_draw_count = 0;
    info.Render();
    assert(hud_draw_count == 2 && hud_draws[0].design == &info.upper);
    assert(hud_draws[1].design == &info.lower && hud_draws[0].y == -hud_draws[1].y);
    replacement.hp = 2500;
    battle.players[1] = &replacement;
    info.ReplaceOpponent();
    assert(info.opponent.player == &replacement && info.opponent.hp == 2500);
    assert(info.opponent.health->gage.value->Fraction() == 0.25f);
    assert(info.combos[1].player == &replacement && info.portraits[1] == &replacement.portrait);
    assert(info.card_banners[1].cards == &replacement.deck);
}

} // namespace
