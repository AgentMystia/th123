#pragma once

#include "input/progress.h"

namespace {

struct StoryRecords {
    int attempts;
    int captures;
    int time;
    int card;
};

StoryRecords records;
unsigned int sound_requests;
unsigned int played_sound;

class OpponentTracker : public RoundObjects {
public:
    OpponentTracker() : old_opponent(0), new_opponent(0) {}
    virtual void ReplaceOpponent(Character* previous, Character* next) {
        old_opponent = previous;
        new_opponent = next;
    }
    Character* old_opponent;
    Character* new_opponent;
};

} // namespace

GameProgress* GetGameProgress() {
    static GameProgress progress;
    return &progress;
}

void GameProgress::RecordStoryCard(int opponent, int player, int card) {
    assert(opponent == 2 && player == 3);
    ++records.attempts;
    records.card = card;
}

void GameProgress::CompleteStoryCard(int opponent, int player, int card, int time) {
    assert(opponent == 2 && player == 3);
    ++records.captures;
    records.card = card;
    records.time = time;
}

ResourceHandle SoundManager::Load(const char* path) {
    char expected[MAX_PATH];
    wsprintfA(expected, "data/se/sample/%03d.wav", sound_requests);
    assert(strcmp(path, expected) == 0);
    return ++sound_requests;
}

void SoundManager::Play(ResourceHandle id) {
    played_sound = id;
}

namespace {

void TestSharedCollision() {
    Hit source, root, child;
    child.parent = &root;
    root.children.push_back(&child);
    source.collision = 3;
    source.hit_stop = 7;
    source.snapshot.collision_limit = 4;
    source.collision_limit = 2;
    root.snapshot.collision_limit = 3;
    child.snapshot.collision_limit = 5;
    root.CopyCollision(source);
    assert(root.collision == 3 && root.hit_stop == 7 && root.collision_limit == 1);
    assert(child.collision == 3 && child.hit_stop == 7 && child.collision_limit == 3);

    // A request walks up to the root. Only that root and its direct children
    // receive the new state. The requester here is one generation farther down.
    Hit descendant;
    descendant.parent = &child;
    child.children.push_back(&descendant);
    descendant.RegisterCollision(2);
    assert(root.collision == 2 && root.collision_limit == 2 && root.hit_stop == 7);
    assert(child.collision == 2 && child.collision_limit == 4 && child.hit_stop == 7);
    assert(!descendant.collision);

    Fighter original, replacement;
    source.controller = &replacement;
    source.opponent = &original;
    root.owner = child.owner = &original;
    root.direction = 1;
    child.direction = -1;
    child.reflections = 2;
    descendant.Reflect(source);
    assert(root.direction == -1 && root.reflections == 1);
    assert(child.direction == 1 && child.reflections == 3);
    assert(root.controller == &replacement && child.controller == &replacement);
    assert(root.opponent == &original && child.opponent == &original);
    assert(root.owner == &original && child.owner == &original);
    assert(!descendant.reflections);
}

void TestCharacterSetup() {
    Fighter fighter, other, replacement;
    OpponentTracker* tracker = new OpponentTracker;
    fighter.objects = tracker;
    fighter.opponent = 0;
    fighter.ReplaceOpponent(&other);
    assert(fighter.opponent == &other && !tracker->new_opponent);
    fighter.ReplaceOpponent(&replacement);
    assert(fighter.opponent == &replacement);
    assert(tracker->old_opponent == &other && tracker->new_opponent == &replacement);

    BackgroundManager background;
    g_BackgroundManager = &background;
    fighter.player_index = 1;
    fighter.auxiliary_textures.push_back(222);
    fighter.auxiliary_textures.push_back(0);
    fighter.SetSpellBackground(0, 30);
    assert(background.textures[0] == 222 && background.textures[1] == 222);
    assert(fighter.background_time == 30 && !fighter.background_index);
    fighter.SetSpellBackground(1, 45);
    assert(background.textures[0] == 222 && !background.textures[1]);
    assert(fighter.background_time == 45 && fighter.background_index == 1);
    fighter.background_time = 0;
    replacement.background_time = 15;
    fighter.SetSpellBackground(1, 20);
    assert(background.textures[0] == 222 && !background.textures[1]);
    g_BackgroundManager = 0;

    fighter.spirit = 100;
    fighter.max_spirit = 200;
    fighter.rebuild_progress = 15;
    fighter.recharge_delay = 60;
    fighter.RestoreSpirit();
    assert(fighter.spirit == 1000 && fighter.max_spirit == 1000);
    assert(!fighter.rebuild_progress && !fighter.recharge_delay && !fighter.background_time);

    fighter.StartTrail(45, 4, 0xff00ff);
    assert(fighter.trail_time == 45 && fighter.trail.interval == 4);
    assert(fighter.trail.color_mask == 0xff00ff);
    fighter.ShakeCamera(6);
    assert(g_Camera.shake_amplitude == 6);
    fighter.SetTimeStop(22);
    assert(fighter.pending_time_stop == 22 && !fighter.time_stop);
    fighter.SetGroundHeight(30, 30, 9);
    assert(fighter.GroundHeight(30.25f) == 9 && !fighter.GroundHeight(-10));
    fighter.SetGroundHeight(30, 30, 0);

    g_CharacterNames[0] = "sample";
    fighter.character_id = 0;
    fighter.sounds[1] = 5;
    int releases = capture.sounds_released;
    fighter.LoadSounds();
    assert(sound_requests == 256 && capture.sounds_released == releases + 1);
    fighter.PlayCharacterSound(255);
    assert(played_sound == 256);
    fighter.PlayCharacterSound(256);
    fighter.PlayCharacterSound(-1);
    assert(played_sound == 256);
    fighter.PlayCharacterSound(0);
    assert(played_sound == 1);
}

void TestStoryCards() {
    Fighter player, boss;
    Gauge hud;
    g_InfoManager = &hud;
    player.character_id = 2;
    boss.character_id = 3;
    boss.opponent = &player;
    boss.player_index = 1;
    CardBanner& banner = hud.card_banners[1];
    banner.Initialize(&boss.deck, 1);
    SetHand(boss, 112, 3);
    boss.hand[1].id = 113;
    boss.hand[2].id = 201;
    SetCard(boss.deck, 113, -1, 6000);
    boss.deck.definitions[113].story_duration = 900;
    SetCard(boss.deck, 201, 2, 3000);
    assert(!boss.NextStoryCard() && boss.cards == 3);
    boss.control_mode = Character::kStoryOpponent;
    boss.story_duration = 360;
    boss.ShowStoryCard(30);
    assert(records.attempts == 1 && records.card == 112);
    assert(banner.active && banner.duration == 30);
    assert(boss.story_time == 360 && boss.cut_in.phase == SpellCutIn::kEntering);
    boss.ShowStoryCard(0);
    assert(!banner.active && records.attempts == 1);
    boss.story_time = 240;
    boss.story_card_captured = true;
    assert(boss.NextStoryCard() && boss.cards == 2);
    assert(records.captures == 1 && records.time == 240 && records.card == 112);
    assert(!boss.story_card_captured && boss.story_time == -1);
    assert(boss.max_hp == 6000 && boss.story_duration == 900);
    boss.ShowStoryCard(10);
    assert(boss.story_time == 900 && records.card == 113);
    assert(boss.NextStoryCard() && boss.cards == 1 && !banner.active);
    assert(boss.max_hp == 3000 && boss.story_duration == -1);
    boss.ShowStoryCard(40);
    assert(boss.story_time == -1);
    boss.story_card_captured = true;
    assert(!boss.NextStoryCard() && !boss.cards);
    assert(records.captures == 1 && records.attempts == 3);
    assert(!boss.NextStoryCard() && !banner.active);
    g_InfoManager = 0;
}

void TestRemoveTopCard() {
    Fighter fighter;
    SetHand(fighter, 100, 3);
    fighter.hand[1].id = 101;
    fighter.hand[2].id = 102;
    SetCard(fighter.deck, 101, -1, 4200);
    SetCard(fighter.deck, 102, CardDefinition::kSpell, 2);
    fighter.max_hp = 9000;
    fighter.hp = 700;
    fighter.RemoveTopCard();
    assert(fighter.cards == 2 && fighter.hand.front().id == 101);
    assert(fighter.max_hp == 4200 && fighter.hp == 700);
    fighter.RemoveTopCard();
    assert(fighter.cards == 1 && fighter.hand.front().id == 102);
    assert(fighter.max_hp == 4200 && fighter.hp == 700);
    fighter.RemoveTopCard();
    assert(!fighter.cards && fighter.hand.empty() && fighter.max_hp == 4200);

    // An empty hand leaves even a stale count unchanged.
    fighter.cards = 1;
    fighter.RemoveTopCard();
    assert(fighter.cards == 1 && fighter.hand.empty() && fighter.max_hp == 4200);
    fighter.cards = 0;
}

void TestCardCosts() {
    Fighter fighter;
    SetHand(fighter, 101, 2);
    fighter.hand[0].cost = 3;
    assert(!fighter.CanUseCard(0) && fighter.CanUseCard(1) && !fighter.CanUseCard(2));
    fighter.weather = Character::kCheaperCards;
    assert(fighter.CanUseCard(0) && fighter.CanUseCard(1));
    fighter.hand[0].cost = 5;
    assert(!fighter.CanUseCard(0));
    fighter.weather = Character::kEndOnCardUse;
    assert(fighter.CanUseCard(0));
    fighter.card_gauge = 200;
    fighter.control_mode = Character::kStoryOpponent;
    fighter.SpendCardGauge(250);
    assert(fighter.card_gauge == 200 && fighter.cards == 2);
    fighter.control_mode = 0;
    fighter.SpendCardGauge(200);
    assert(!fighter.card_gauge && fighter.cards == 2);

    PatternData pattern;
    CEffectManager<EffectObject> effects;
    g_EffectManager = &effects;
    pattern.frames.resize(1);
    effects.textures.push_back(222);
    for (int id = 160; id <= 165; ++id) {
        effects.patterns[id] = &pattern;
    }
    fighter.weather = Character::kShortenOnCardLoss;
    g_WeatherTimer = 23;
    fighter.SpendCardGauge(100);
    assert(fighter.card_gauge == 400 && fighter.cards == 1);
    assert(g_WeatherTimer == 17 && effects.active.size() == 8);
    std::list<EffectObjectBase*>::iterator it = effects.active.begin();
    EffectObjectBase* card = *it++;
    assert(card->action == 160 && card->owner == &fighter && card->layer == 1);
    assert(card->position.x == fighter.position.x && card->position.y == fighter.position.y + 100);
    const int ids[] = { 162, 162, 163, 163, 164, 164, 165 };
    for (int i = 0; i < 7; ++i, ++it) {
        EffectObjectBase* piece = *it;
        assert(piece->action == ids[i] && piece->owner == card);
        assert(piece->position.x == card->position.x && piece->position.y == card->position.y);
        assert(piece->direction == card->direction && piece->layer == 1);
    }
    fighter.RemoveTopCard();
    assert(!fighter.cards && !fighter.CanUseCard(0));
    fighter.SpendCardGauge(450);
    assert(!fighter.card_gauge && effects.active.size() == 8);
    g_EffectManager = 0;
}

void TestWeatherAnnounce() {
    Fighter fighter;
    PatternData pattern;
    Gauge hud;
    g_InfoManager = &hud;
    pattern.frames.resize(1);
    hud.effects.textures.push_back(222);
    for (int i = 0; i < 20; ++i) {
        g_WeatherEffects[i] = 100 + 10 * i;
        hud.effects.patterns[104 + 10 * i] = &pattern;
        hud.effects.patterns[102 + 10 * i] = &pattern;
    }
    g_WeatherId = Character::kNoWeather;
    g_ForecastId = 19;
    for (int i = 0; i < 20; ++i) {
        fighter.AdvanceWeather();
        assert(g_ForecastId == i && hud.effects.active.back()->action == 104 + 10 * i);
    }
    fighter.SetForecast(Character::kNoWeather);
    assert(g_ForecastId == 19 && hud.effects.active.size() == 20);
    SeedRandom(123);
    fighter.ActivateWeather(19, false);
    assert(g_WeatherId == 13 && g_ForecastId == 19);
    assert(hud.effects.active.back()->action == 292 && capture.sound == 53);
    fighter.AdvanceWeather();
    assert(g_ForecastId == 19);
    fighter.ActivateWeather(2, false);
    assert(g_ForecastId == 2 && g_WeatherId == 2);
    fighter.ActivateWeather(Character::kNoWeather, false);
    assert(g_WeatherId == Character::kNoWeather && hud.effects.active.size() == 22);
    g_WeatherTimer = 101;
    fighter.weather = 3;
    fighter.ReduceSkillWeather();
    assert(g_WeatherTimer == 90);
    fighter.weather = Character::kFastRecharge;
    fighter.ReduceSkillWeather();
    assert(g_WeatherTimer == 80);
    fighter.weather = 9;
    fighter.ReduceSkillWeather();
    assert(g_WeatherTimer == 71);
    fighter.weather = Character::kNoWeather;
    fighter.ReduceSkillWeather();
    assert(g_WeatherTimer == 71);
    g_WeatherEffects.clear();
    g_InfoManager = 0;
}

} // namespace
