#pragma once

namespace {

typedef CharacterFrameData AttackFrame;

class ContactEffects : public FrameEffects {
public:
    virtual EffectObjectBase* Create(short id, float x, float y, char direction, char layer,
                                     AnimationObject* owner) {
        assert((direction == 1 || direction == -1) && layer == 1 && !owner);
        ids.push_back(id);
        contact_x = x;
        contact_y = y;
        return 0;
    }

    std::vector<short> ids;
};

class ContactHud : public FrameHud {
public:
    ContactHud() : broken(0) {}
    virtual void CreateSpiritEffect(int id, int slot, int value) {
        assert(id == kBreakOrb && slot == 1 && value == 4);
        ++broken;
    }
    int broken;
};

const Box body = { -10, -10, 10, 10 };

void AddHitbox(AttackFrame& frame) {
    frame.hitboxes.push_back(body);
    frame.hit_edges.push_back(0);
    frame.damage = 120;
    frame.chip_damage = 20;
    frame.spirit_damage = 100;
    frame.stagger_damage = 100;
    frame.limit = 25;
    frame.rate = 750;
    frame.hit_level = 1;
    frame.attacker_hit_stop = 5;
    frame.defender_hit_stop = 7;
    frame.attacker_block_stop = 3;
    frame.defender_block_stop = 4;
    frame.hit_card_gain = 100;
    frame.block_card_gain = 60;
    frame.recovery_delay = 30;
    frame.hit_sound = 12;
    frame.hit_effect = 38;
    frame.knockback_x = 6;
    frame.knockback_y = 8;
}

// Start from the game's own round reset. Actors can receive action changes,
// but the fixture does not advance into an animation from the asset archive.
struct ContactPair {
    ContactPair() : left(0), right(1) {
        left.opponent = &right;
        right.opponent = &left;
        battle.players[0] = &left;
        battle.players[1] = &right;
        battle.ResetOverlap();
        for (int i = 0; i < 2; ++i) {
            Fighter& player = *static_cast<Fighter*>(battle.players[i]);
            player.control_mode = 0;
            player.Character::ResetRound();
            player.counter_damage_scale = 1;
            player.airborne = false;
            player.current_frame.frame_flags = AttackFrame::kStanding;
            player.current_frame.hurtboxes.push_back(body);
            player.position.x = i ? 610.0f : 600.0f;
            player.input_device = &devices[i];
            devices[i].manager = 0;
        }
        AddHitbox(left.current_frame);
        left.collision_limit = 2;
    }

    CBattleManager battle;
    BattleController devices[2];
    Fighter left, right;
};

void TestDoubleHit(ContactEffects& effects) {
    ContactPair pair;
    Fighter& left = pair.left;
    Fighter& right = pair.right;
    AddHitbox(right.current_frame);
    right.collision_limit = 2;
    left.hp = left.max_hp = right.hp = right.max_hp = 120;
    left.current_frame.air_hit_action = right.current_frame.air_hit_action = 70;
    effects.ids.clear();
    pair.battle.ResolveAttacks();
    // Hits from both sides were collected before either player was knocked out.
    assert(left.knocked_out && right.knocked_out && !left.hp && !right.hp);
    assert(!left.knockout_snapshot && !right.knockout_snapshot);
    assert(left.snapshot.hp == 120 && right.snapshot.hp == 120);
    assert(left.action == 71 && right.action == 71);
    assert(left.combo_hits == 1 && right.combo_hits == 1);
    assert(left.collision_limit == 1 && right.collision_limit == 1);
    assert(left.combo_damage == 120 && right.combo_damage == 120);
    assert(effects.ids.size() == 6 && effects.ids.front() == 201 && effects.ids.back() == 38);
    assert(effects.contact_x == 605 && effects.contact_y == 0);
    assert(capture.sound == 12);

    pair.battle.ResolveAttacks();
    assert(left.knockout_snapshot && right.knockout_snapshot);
    assert(pair.battle.attackers[0].empty() && pair.battle.attackers[1].empty());
    assert(effects.ids.size() == 6);
}

void TestHitModifiers() {
    for (int i = 0; i < 3; ++i) {
        ContactPair pair;
        Fighter& left = pair.left;
        Fighter& right = pair.right;
        left.hp = 5000;
        left.life_drain = 0.5f;
        left.card_drain = 0.5f;
        right.damage_reflection = 0.25f;
        right.card_gauge = 80;
        if (i == 1)
            left.current_frame.stagger_damage = 99;
        if (i == 2) {
            left.current_frame.ground_hit_action = 71;
            left.forced_counters = 1;
            g_WeatherId = 16;
            g_WeatherTimer = 999;
        }
        pair.battle.ResolveAttacks();
        int damage = i == 2 ? 160 : 120;
        assert(right.hp == right.max_hp - damage && left.hp == 5000 + damage / 4);
        assert(left.combo_hits == 1 && left.combo_damage == damage && left.combo_rate == 0.75f);
        assert(left.combo_limit == 25 && right.limit == 25);
        assert(left.card_gauge == 100 && right.card_gauge == 30 && pair.battle.card_delta[1] == -50);
        assert(left.hit_stop == 5 && right.hit_stop == 7 && right.struck_by_melee);
        assert(left.collision == (i == 1 ? 7 : 1));
        if (i == 0) {
            assert(right.action == 51 && right.recovery_delay == 30);
        } else if (i == 1) {
            assert(right.action == 0 && right.limit_delay == 20 && right.stagger == 99);
        } else {
            assert(right.action == 74 && !left.forced_counters && right.recovery_delay == 60);
            assert(right.knockback.x == 9 && right.knockback.y == 12 && g_WeatherTimer == 749);
            g_WeatherId = Character::kNoWeather;
        }
    }

    // At 120 damage these fractions give 15 and 7.5. Drain and reflection
    // truncate separately, before the signed change to the attacker's HP.
    for (int i = 0; i < 2; ++i) {
        ContactPair pair;
        pair.left.hp = 5000;
        pair.left.life_drain = i ? 0.0625f : 0.125f;
        pair.right.damage_reflection = i ? 0.125f : 0.0625f;
        pair.battle.ResolveAttacks();
        const int change = i ? -8 : 8;
        assert(pair.left.combo_damage == 120 && pair.battle.hp_delta[0] == change);
        assert(pair.left.hp == 5000 + change && pair.battle.hp_delta[1] == 0);
    }
}

void TestGrazeThresholds() {
    struct Cost {
        bool special;
        unsigned int flags;
        int threshold;
        int spent;
        int delay;
    };
    static const Cost cases[] = {
        { false, AttackFrame::kProjectile | AttackFrame::kGrazeCostsSpirit, 4, 4, 30 },
        { true, AttackFrame::kProjectile | AttackFrame::kGrazeCostsSpirit, 10, 10, 60 },
        { true, AttackFrame::kProjectile, 30, 4, 30 },
        { true, 0, 50, 50, 60 }
    };
    for (int i = 0; i < 4; ++i) {
        const Cost& cost = cases[i];
        for (int offset = -1; offset <= 0; ++offset) {
            ContactPair pair;
            Fighter& attacker = pair.left;
            Fighter& target = pair.right;
            target.can_graze_strikes = cost.special;
            target.spirit = static_cast<short>(cost.threshold + offset);
            target.current_frame.frame_flags |= AttackFrame::kGraze;
            attacker.current_frame.attack_flags = cost.flags;
            pair.battle.ResolveAttacks();
            if (offset < 0) {
                assert(!target.graze_count && target.hp == target.max_hp - 120);
                assert(attacker.collision == 1 && target.spirit == cost.threshold - 1);
            } else {
                assert(target.graze_count == 1 && target.hp == target.max_hp);
                assert(target.spirit == cost.threshold - cost.spent);
                assert(target.recharge_delay == cost.delay);
                assert(attacker.collision == (cost.flags ? 6 : 0));
                assert(attacker.collision_limit == (cost.flags ? 1 : 2));
            }
        }
    }
}

void TestGuards(ContactHud& hud) {
    for (int mode = 0; mode < 4; ++mode) {
        ContactPair pair;
        Fighter& attacker = pair.left;
        Fighter& target = pair.right;
        target.current_frame.frame_flags |= AttackFrame::kCanGuard;
        target.input.horizontal = 1;
        target.input.vertical = 0;
        target.spirit = mode == 3 ? 100 : 500;
        target.hp = target.max_hp = 10;
        target.card_gauge = 100;
        attacker.current_frame.attack_flags = AttackFrame::kProjectile |
            (mode == 1 ? AttackFrame::kCrouchBlock : AttackFrame::kStandBlock);
        if (mode == 2) {
            target.airborne = true;
            attacker.current_frame.attack_flags |= AttackFrame::kAirBlock;
        }
        attacker.card_gain_scale = 2;
        attacker.card_drain = 0.5f;
        pair.battle.ResolveAttacks();
        assert(target.hp == 1 && !target.knocked_out);
        assert(attacker.collision == 2 && attacker.collision_limit == 1);
        assert(attacker.hit_stop == 3 && target.hit_stop == 4);
        assert(!target.struck_by_melee);
        if (mode == 3) {
            assert(target.action == 143 && hud.broken == 1);
            assert(target.max_spirit == Character::kFullSpirit - Character::kOrbCapacity);
            assert(target.spirit == target.max_spirit);
            assert(attacker.card_gauge == 60 && target.card_gauge == 85);
        } else {
            assert(target.spirit == (mode == 1 ? 300 : 400));
            assert(target.action == (mode == 0 ? 151 : mode == 1 ? 160 : 158));
            assert(attacker.card_gauge == 120 && target.card_gauge == (mode == 1 ? 85 : 70));
        }
    }
}

void TestDefenseWindows() {
    for (int i = 0; i < 4; ++i) {
        ContactPair pair;
        pair.left.current_frame.attack_flags = 0x2000 << i;
        pair.right.current_frame.frame_flags |= 0x8000 << i;
        pair.battle.ResolveAttacks();
        assert(pair.left.collision == 3 && pair.right.collision == 3);
        assert(pair.left.collision_limit == 2 && pair.right.hp == pair.right.max_hp);
    }
    const unsigned int ignore = AttackFrame::kIgnoreProjectileImmunity;
    const unsigned int shot = AttackFrame::kProjectile;
    struct Window {
        unsigned int attack, frame;
        bool pushbox, hit;
    };
    static const Window windows[] = {
        { 0, AttackFrame::kStrikeInvincible, false, false },
        { shot, AttackFrame::kStrikeInvincible, false, true },
        { shot, AttackFrame::kProjectileInvincible, false, false },
        { shot | ignore, AttackFrame::kProjectileInvincible, false, true },
        { AttackFrame::kThrow, 0, false, false },
        { AttackFrame::kThrow, 0, true, true },
        { AttackFrame::kThrow, AttackFrame::kNoThrow, true, false },
        { AttackFrame::kThrow, AttackFrame::kThrowInvincible, true, false },
        { shot | AttackFrame::kUngrazable, AttackFrame::kGraze, false, true }
    };
    for (unsigned int i = 0; i < sizeof(windows) / sizeof(windows[0]); ++i) {
        ContactPair pair;
        pair.left.current_frame.attack_flags = windows[i].attack;
        pair.right.current_frame.frame_flags |= windows[i].frame;
        if (windows[i].pushbox)
            pair.right.current_frame.pushbox = new Box(body);
        pair.battle.ResolveAttacks();
        assert(pair.right.hp == pair.right.max_hp - (windows[i].hit ? 120 : 0));
        assert(pair.left.collision_limit == (windows[i].hit ? 1 : 2));
    }
}

void TestReactions() {
    struct Case {
        unsigned stance, flags;
        unsigned short ground, air;
        int action;
    };
    const unsigned stand = AttackFrame::kStanding;
    const unsigned air = AttackFrame::kAirborne;
    const unsigned counter = AttackFrame::kCounterVulnerable;
    const unsigned strong = AttackFrame::kCanCounter;
    const Case reactions[] = {
        { stand, AttackFrame::kHighReaction, 0, 0, 57 },
        { AttackFrame::kCrouching, 0, 0, 0, 63 },
        { stand, 0, 71, 0, 71 },
        { stand | counter, strong, 0, 73, 52 },
        { stand | counter, strong | AttackFrame::kHighReaction, 0, 71, 58 },
        { stand | counter, strong, 71, 0, 74 },
        { stand | counter, strong, 73, 0, 88 },
        { stand | counter, strong, 77, 0, 77 },
        { air, 0, 71, 0, 70 },
        { air | counter, strong, 71, 0, 70 },
        { air, 0, 73, 71, 71 },
        { air | counter, strong, 73, 71, 74 },
        { air | counter, strong, 71, 73, 88 },
        { air | counter, strong, 71, 76, 76 }
    };
    for (unsigned i = 0; i < sizeof(reactions) / sizeof(reactions[0]); ++i) {
        ContactPair pair;
        const Case& test = reactions[i];
        pair.right.current_frame.frame_flags = test.stance;
        pair.left.current_frame.attack_flags = test.flags;
        pair.left.current_frame.ground_hit_action = test.ground;
        pair.left.current_frame.air_hit_action = test.air;
        pair.battle.ResolveAttacks();
        assert(pair.right.action == test.action);
        assert(pair.left.combo_damage == ((test.stance & counter) ? 160 : 120));
    }

    ContactPair limit;
    limit.left.current_frame.air_hit_action = 70;
    limit.left.current_frame.limit = 100;
    limit.battle.ResolveAttacks();
    assert(limit.right.action == 71 && limit.right.limit == 100);
    assert(!limit.right.knocked_out && limit.right.hp == limit.right.max_hp - 120);
}

void TestArmorAndPractice() {
    for (int i = 0; i < 3; ++i) {
        ContactPair pair;
        pair.right.current_frame.frame_flags |= i == 0 ? AttackFrame::kHalfArmor
                                                      : AttackFrame::kFullArmor;
        if (i == 2)
            pair.left.current_frame.attack_flags = AttackFrame::kIgnoreArmor;
        pair.battle.ResolveAttacks();
        assert(pair.right.hp == pair.right.max_hp - 120);
        assert(pair.right.stagger == (i == 0 ? 50 : 0));
        assert(pair.right.action == (i == 2 ? 51 : 0));
        assert(pair.left.collision == (i == 2 ? 1 : 7));
        if (i == 0) {
            // Two half-strength impacts reach the normal stagger threshold.
            pair.left.collision = 0;
            pair.battle.ResolveAttacks();
            assert(!pair.right.stagger && pair.right.action == 51);
            assert(pair.left.combo_hits == 2);
        }
    }
    g_GameMode = kPracticeMode;
    int previous = g_PracticeSettings->counter_hit;
    for (int i = 0; i < 2; ++i) {
        ContactPair pair;
        pair.left.current_frame.attack_flags = AttackFrame::kCanCounter;
        pair.left.current_frame.ground_hit_action = 73;
        g_PracticeSettings->counter_hit = i;
        pair.battle.ResolveAttacks();
        assert(pair.right.action == (i ? 73 : 88));
        assert(pair.left.combo_damage == (i ? 120 : 160));
    }
    g_PracticeSettings->counter_hit = previous;
    g_GameMode = kVersusPlayerMode;
}

} // namespace
