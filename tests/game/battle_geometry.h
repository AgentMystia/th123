#pragma once

namespace {

void TestRotatedBoxes(CBattleManager& battle) {
    // A diamond with horizontal and vertical radii of ten. For this shape
    // we can derive inclusion independently using Manhattan distance.
    const Box diamond = { -10, 0, 10, 0 };
    const BoxEdges axes = { 10, -10, 10, 10 };
    // Edge ties are orientation dependent and have separate tests below.
    for (int y = -21; y <= 21; ++y) {
        for (int x = -21; x <= 21; ++x) {
            int radius = abs(x) + abs(y);
            assert(battle.Contains(diamond, axes, x, y) == (radius <= 10 ? -1 : 0));
            if (radius == 20)
                continue;
            const Box other = { x - 10, y, x + 10, y };
            battle.ResetOverlap();
            assert(battle.Intersect(diamond, axes, other, axes) == (radius < 20));
            if (radius < 20) {
                assert(battle.overlap.x1 == max(-10, x - 10));
                assert(battle.overlap.x2 == min(10, x + 10));
                assert(battle.overlap.y1 == max(-10, y - 10));
                assert(battle.overlap.y2 == min(10, y + 10));
            }
        }
    }

    // Zero cross products are treated like positive ones. A segment ending
    // exactly on the other line exposes the orientation-dependent tie.
    assert(battle.Crosses(-1, 0, 1, 0, 0, -1, 0, 1) == -1);
    assert(!battle.Crosses(-1, 0, 1, 0, 0, 0, 2, 0));
    assert(!battle.Crosses(-1, 0, 1, 0, 0, -1, 0, 0));
    assert(battle.Crosses(1, 0, -1, 0, 0, -1, 0, 0) == -1);

    const Box corner = { 7, 7, 9, 9 };
    const Box touching = { 5, 5, 7, 7 };
    const Box inside = { 4, 4, 7, 7 };
    battle.ResetOverlap();
    assert(!battle.Intersect(diamond, axes, corner));
    assert(battle.Intersect(diamond, axes, touching));
    battle.ResetOverlap();
    assert(battle.Intersect(diamond, axes, inside));
    assert(battle.overlap.x1 == 4 && battle.overlap.y2 == 7);
}

void TestExtraBox() {
    Hit object;
    assert(!object.extra_box);
    object.SetExtraBox(8, -2, -6, 4, 90, -1, 3);
    const ExtraBox* extra = object.extra_box;
    assert(extra && extra->box.x1 == -6 && extra->box.x2 == 8);
    assert(extra->box.y1 == -2 && extra->box.y2 == 4);
    assert(extra->angle == 90 && extra->pivot_x == -1 && extra->pivot_y == 3);

    object.SetExtraBox(0, 18, 5, -4, -20, 7, -9);
    assert(object.extra_box == extra && extra->box.x1 == 0 && extra->box.x2 == 5);
    assert(extra->box.y1 == -4 && extra->box.y2 == 18);
    assert(extra->angle == -20 && extra->pivot_x == 7 && extra->pivot_y == -9);

    object.SetExtraBox(7, 3, 7, 3, 0, 0, 0);
    assert(extra->box.x1 == 7 && extra->box.x2 == 7);
    assert(extra->box.y1 == 3 && extra->box.y2 == 3);
}

void TestBoxPairs(CBattleManager& battle) {
    TestExtraBox();
    Hit first, second;
    CollisionSnapshot& a = first.snapshot;
    CollisionSnapshot& b = second.snapshot;
    Box area = { -4, -4, 6, 6 };
    Box inset = { 0, 0, 4, 4 };
    Box diamond = { -10, 0, 10, 0 };
    BoxEdges edges = { 10, -10, 10, 10 };

    a.hitboxes[0] = area;
    a.hitboxes[1] = inset;
    a.hit_count = 2;
    b.hurtboxes[0] = area;
    b.hurt_count = 1;
    battle.ResetOverlap();
    assert(battle.OverlapAttack(&first, &second));
    assert(battle.overlap.x1 == 0 && battle.overlap.x2 == 4);
    assert(!battle.OverlapHurtboxes(&first, &second));
    assert(!battle.OverlapPushbox(&first, &second));
    b.pushbox = &area;
    battle.ResetOverlap();
    assert(battle.OverlapPushbox(&first, &second));
    assert(battle.overlap.y1 == 0 && battle.overlap.y2 == 4);

    a.hurt_count = a.hit_count = 1;
    for (int mask = 0; mask < 4; ++mask) {
        a.hitboxes[0] = a.hurtboxes[0] = mask & 1 ? diamond : area;
        a.hit_edges[0] = a.hurt_edges[0] = mask & 1 ? &edges : 0;
        b.hurtboxes[0] = mask & 2 ? diamond : area;
        b.hurt_edges[0] = mask & 2 ? &edges : 0;
        battle.ResetOverlap();
        assert(battle.OverlapAttack(&first, &second));
        assert(battle.OverlapHurtboxes(&first, &second));
        assert(battle.overlap.x1 == (mask == 3 ? -10 : -4));
        assert(battle.OverlapPushbox(&first, &second));
        assert(battle.overlap.x1 == -4 && battle.overlap.x2 == 6);
    }
    battle.ResetOverlap();
}

void TestDirectDamage(CBattleManager& battle) {
    Fighter attacker(0), target(1);
    attacker.owner = attacker.controller = &attacker;
    target.owner = target.controller = &target;
    attacker.opponent = &target;
    attacker.hp = 950;
    attacker.max_hp = 1000;
    target.hp = target.max_hp = 1000;
    target.action = 0;
    target.limit_delay = 0;
    target.control_mode = 0;
    target.cards = target.card_gauge = 0;
    target.max_cards = Character::kHandSize;
    target.accumulated_damage = 0;
    target.damage_accumulation_scale = 0.5f;
    attacker.attack_scale = 2;
    target.defense_scale = 1;
    attacker.life_drain = 0.5f;
    attacker.card_drain = 0;
    target.damage_reflection = 0.25f;
    g_GameMode = kVersusPlayerMode;
    assert(g_BattleManager == &battle);
    attacker.ApplyDamage(60, 750, 3, true);
    assert(target.hp == 880 && target.accumulated_damage == 60);
    assert(attacker.hp == 1000 && target.card_gauge == 6);
    assert(attacker.combo_hits == 3 && attacker.combo_damage == 120 && attacker.combo_rate == 0.75f);

    // Continue the combo without applying the health or combo multipliers.
    // The second HP check uses the same multiplier without stacking.
    target.limit_delay = 1;
    attacker.hp = 500;
    attacker.card_drain = 0.25f;
    battle.ApplyDamage(&attacker, &target, 880, 500, 1, false);
    assert(target.knocked_out && !target.hp && target.card_gauge == 6);
    assert(attacker.hp == 940 && attacker.combo_rate == 0.375f);
    assert(attacker.combo_hits == 4 && attacker.combo_damage == 1000);
    assert(target.accumulated_damage == 500);

    // Only the target's positive multiplier enables the second branch.
    // A negative attacker multiplier now drains health, down to one HP.
    attacker.life_drain = -0.5f;
    attacker.hp = 30;
    target.knocked_out = false;
    target.hp = 1000;
    battle.ApplyDamage(&attacker, &target, 100, 1000, 1, false);
    assert(attacker.hp == 1 && target.hp == 900 && !target.knocked_out);
    target.damage_reflection = 0;
    attacker.hp = 30;
    battle.ApplyDamage(&attacker, &target, 100, 1000, 1, false);
    assert(attacker.hp == 30 && target.hp == 800);
}

} // namespace
