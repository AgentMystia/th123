#pragma once

namespace {

void InstallPattern(Fighter& fighter, int action, short lock) {
    fighter.sequence_data.action_lock = lock;
    (*fighter.patterns)[action] = &fighter.sequence_data;
}

class MotionFighter : public Fighter {
public:
    virtual void SetSequence(short index) { sequence = index; }
};

void TestMovementCancels() {
    MotionFighter fighter;
    InstallPattern(fighter, Character::kJumpCancel, 40);
    InstallPattern(fighter, Character::kJumpCancelBack, 40);
    InstallPattern(fighter, Character::kJumpCancelForward, 40);
    InstallPattern(fighter, Character::kDashForward, 40);
    InstallPattern(fighter, Character::kDashBack, 40);
    assert(fighter.ActionLock(Character::kDashBack) == 40);

    fighter.input.vertical = -1;
    assert(!fighter.TryJumpCancel(39, 0));
    assert(fighter.TryJumpCancel(40, 0));
    assert(fighter.action == Character::kJumpCancel);
    fighter.input.horizontal = -1;
    fighter.input.buttons[3] = 1;
    assert(fighter.TryJumpCancel(5, 0));
    assert(fighter.action == Character::kJumpCancelBack);
    fighter.input = CharacterInput();
    fighter.movement_commands = Character::kHighJumpForward;
    assert(!fighter.TryJumpCancel(41, 0));
    assert(fighter.TryJumpCancel(41, CharacterFrameData::kCanJumpCancel));
    assert(fighter.action == Character::kJumpCancelForward);

    fighter.action = Character::kFirstSkill;
    fighter.collision = 3;
    fighter.movement_commands = Character::kDoubleRight;
    assert(!fighter.TryDash(4, 0));
    fighter.collision = 1;
    assert(!fighter.TryDash(41, CharacterFrameData::kCanJumpCancel));
    assert(fighter.TryDash(4, 0));
    assert(fighter.action == Character::kDashForward);
    fighter.action = Character::kDashStop;
    assert(!fighter.TryDash(4, 0));
    fighter.position.x = 40;
    fighter.movement_commands = Character::kDoubleLeft;
    fighter.sequence = 0;
    assert(fighter.TryWallDash(41, CharacterFrameData::kCanJumpCancel));
    assert(fighter.action == Character::kDashBack && fighter.sequence == 4);

    InstallPattern(fighter, Character::kAirDashForward, 40);
    InstallPattern(fighter, Character::kAirDashBack, 40);
    InstallPattern(fighter, Character::kFlight, 40);
    fighter.action = Character::kIdle;
    fighter.direction = -1;
    fighter.speed.y = 1;
    fighter.position.y = 100;
    fighter.movement_commands = Character::kDoubleLeft;
    assert(!fighter.TryAirDashForward(0, 0, 2, 2));
    fighter.position.y = 101;
    assert(fighter.TryAirDashForward(0, 0, 2, 2));
    assert(fighter.action == Character::kAirDashForward && fighter.air_moves == 1);
    fighter.sequence = 1;
    assert(!fighter.TryAirDashForward(0, 0, 2, 2));
    fighter.movement_commands = Character::kDoubleRight;
    fighter.speed.y = -1;
    fighter.position.y = 20;
    assert(fighter.TryAirDashBack(0, 0, 2, 2));
    assert(fighter.action == Character::kAirDashBack && fighter.air_moves == 2);
    assert(!fighter.TryAirDashBack(0, 0, 2, 1));

    fighter.input.buttons[3] = 1;
    fighter.air_moves = 0;
    assert(!fighter.TryFlight(0, 0, 2));
    static const float angles[3][3] = {
        {45, 90, 135},
        {0, 0, 180},
        {-45, -90, -135}
    };
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            if (x || y) {
                fighter.input.horizontal = x;
                fighter.input.vertical = y;
                fighter.air_moves = 0;
                assert(fighter.TryFlight(0, 0, 2));
                assert(fighter.action == Character::kFlight && fighter.air_moves == 1);
                assert(fighter.action_values[1] == angles[y + 1][x + 1]);
            }
        }
    }
}

void SetHand(Fighter& fighter, short id, char count) {
    fighter.hand.clear();
    fighter.hand.resize(count);
    for (int i = 0; i < count; ++i) {
        fighter.hand[i].id = id;
        fighter.hand[i].cost = 1;
    }
    fighter.cards = count;
    SetCard(fighter.deck, id, 0, 1);
}

void TestCardActions() {
    Fighter fighter;
    Gauge hud;
    PatternData pattern;
    CEffectManager<EffectObject> effects;
    g_EffectManager = &effects;
    pattern.frames.resize(1);
    effects.textures.push_back(222);
    effects.patterns[71] = &pattern;
    for (int i = 1; i <= 4; ++i) {
        effects.patterns[130 + i] = &pattern;
    }
    hud.card_banners[0].Initialize(&fighter.deck, 0);

    InstallPattern(fighter, 690, 50);
    InstallPattern(fighter, 695, 50);
    InstallPattern(fighter, 696, 50);
    fighter.action = Character::kIdle;
    fighter.input.horizontal = 1;
    SetHand(fighter, 105, 1);
    assert(fighter.TrySystemCard(50));
    assert(fighter.action == 690 && fighter.cards == 1);
    fighter.weather = Character::kShortenOnCardUse;
    g_WeatherTimer = 23;
    fighter.base_skill_levels[5] = -1;
    fighter.UseFourColumnSkill();
    assert(!fighter.cards && fighter.used_cards.back() == 105);
    assert(fighter.base_skill_levels[5] == 1 && fighter.skill_levels[5] == 1);
    assert(fighter.base_skill_levels[1] == -1 && fighter.base_skill_levels[9] == -1);
    assert(fighter.base_skill_levels[13] == -1 && fighter.base_skill_levels[2] == 0);
    assert(effects.active.front()->action == 71 && effects.active.back()->action == 131);
    assert(g_WeatherTimer == 17);
    SetHand(fighter, 110, 1);
    fighter.weather = Character::kEndOnCardUse;
    fighter.base_skill_levels[10] = 4;
    fighter.UseFiveColumnSkill();
    assert(fighter.base_skill_levels[10] == 4 && fighter.skill_levels[10] == 4);
    assert(fighter.base_skill_levels[0] == -1 && fighter.base_skill_levels[5] == -1);
    assert(effects.active.back()->action == 134 && g_WeatherTimer == 1);

    fighter.input = CharacterInput();
    SetHand(fighter, 3, 1);
    fighter.action = Character::kIdle;
    fighter.card_dash = false;
    assert(!fighter.TrySystemCard(51));
    assert(fighter.TrySystemCard(50));
    assert(fighter.action == Character::kDashForward && fighter.card_dash && !fighter.cards);
    assert(fighter.spirit == 600 && fighter.recharge_delay == 300);
    fighter.action = 500;
    fighter.skill_chain_count = 3;
    fighter.SpendSpirit(400, 50);
    assert(fighter.spirit == 500 && fighter.recharge_delay == 300);
    fighter.SpendSpirit(2000, 350);
    assert(!fighter.spirit && fighter.recharge_delay == 350);

    fighter.action = Character::kFirstGuard;
    fighter.guard_push_used = false;
    fighter.spirit = 100;
    fighter.recharge_delay = 0;
    SetHand(fighter, 12, 5);
    assert(fighter.TrySystemCard(60));
    assert(fighter.guard_push_used && fighter.guard_push == 15);
    assert(!fighter.spirit && fighter.recharge_delay == 80 && fighter.cards == 5);
    assert(!fighter.TrySystemCard(60));
    assert(effects.active.back()->position.y == fighter.position.y + 100);

    SetHand(fighter, 13, 1);
    fighter.action = Character::kAirGuardAction;
    assert(!fighter.TrySystemCard(50));
    fighter.action = Character::kLastGroundGuard;
    assert(fighter.TrySystemCard(50) && fighter.action == 696);
    g_WeatherTimer = 0;
    g_EffectManager = 0;
    g_InfoManager = 0;
}

} // namespace
