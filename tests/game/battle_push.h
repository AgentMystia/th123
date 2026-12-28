#pragma once

namespace {

void PlaceForPush(Character& player, float x, int direction, float speed) {
    player.position.x = x;
    player.position.y = 0;
    player.direction = static_cast<char>(direction);
    player.speed.x = speed;
    player.speed.y = 0;
    player.movement_scale.x = player.movement_scale.y = 1;
    player.recoil_x = 0;
    player.clamp_horizontal = true;
    player.clamp_vertical = false;
    player.hit_stop = player.time_stop = 0;
}

void TestWallPush(CBattleManager& battle, int pinned, int side) {
    Character& fixed = *battle.players[pinned];
    Character& other = *battle.players[1 - pinned];
    const int wall = side > 0 ? kWallMargin : kStageWidth - kWallMargin;
    PlaceForPush(fixed, wall, side, 2);
    PlaceForPush(other, wall + side * 9, -side, 6);
    battle.ResolvePush();
    assert(fixed.position.x == wall && other.position.x == wall + side * 19);
    assert(fixed.push_x == -2 && other.push_x == -6);
    fixed.Move();
    other.Move();
    assert(fixed.position.x == wall && other.position.x == wall + side * 19);

    // Both now touch the same wall. The occupant keeps priority even when
    // the newcomer is slot zero and the pair is moving away from the wall.
    other.position.x = static_cast<float>(wall);
    fixed.speed.x = 7;
    battle.ResolvePush();
    assert(fixed.position.x == wall && other.position.x == wall + side * 19);
    assert(!fixed.push_x && !other.push_x);

    // The previous owner leaves and the other fighter reaches the wall.
    fixed.position.x += side * 9;
    other.position.x = static_cast<float>(wall);
    battle.ResolvePush();
    assert(fixed.position.x == wall + side * 19 && other.position.x == wall);
}

void TestPush() {
    CBattleManager battle;
    Fighter a(0), b(1);
    battle.players[0] = &a;
    battle.players[1] = &b;
    a.opponent = &b;
    b.opponent = &a;
    battle.ResetOverlap();
    const Box box = { -10, -10, 10, 10 };
    a.current_frame.pushbox = new Box(box);
    a.push_x = b.push_x = 11;
    battle.ResolvePush();
    assert(!a.push_x && !b.push_x);
    b.current_frame.pushbox = new Box(box);

    // Eight pixels of intersection produce two 3.5-pixel corrections.
    // The pair's mean velocity is +2 after conversion to world space.
    PlaceForPush(a, 500, 1, 6);
    PlaceForPush(b, 512, -1, 2);
    battle.ResolvePush();
    assert(a.position.x == 496.5f && b.position.x == 515.5f);
    assert(a.push_x == -4 && b.push_x == -4);
    assert(battle.overlap.x1 == -10000 && battle.overlap.x2 == 10000);
    a.Move();
    b.Move();
    assert(a.position.x == 498.5f && b.position.x == 517.5f);

    // Ground height rounds the prospective x coordinate to the nearest
    // integer. A step exactly five pixels high is still passable.
    for (int mask = 0; mask < 4; ++mask) {
        g_GroundHeight[497] = kStepHeight + (mask & 1);
        g_GroundHeight[516] = kStepHeight + (mask >> 1);
        PlaceForPush(a, 500, 1, -1);
        PlaceForPush(b, 512, -1, -1);
        battle.ResolvePush();
        assert(a.position.x == (mask & 1 ? 500.0f : 496.5f));
        assert(b.position.x == (mask & 2 ? 512.0f : 515.5f));
        assert(!a.push_x && !b.push_x);
    }
    g_GroundHeight[497] = g_GroundHeight[516] = 0;

    // Separated, touching, fractional overlap and a tie at the same center.
    for (int height = 0; height <= 20; ++height) {
        PlaceForPush(a, 640, 1, 0);
        PlaceForPush(b, 640, -1, 0);
        a.position.y = static_cast<float>(height);
        battle.ResolvePush();
        float offset = height == 20 ? 0.0f : height ? 9.5f : -9.5f;
        assert(a.position.x == 640 + offset && b.position.x == 640 - offset);
    }
    PlaceForPush(a, 500, 1, 6);
    PlaceForPush(b, 519.5f, -1, 2);
    battle.ResolvePush();
    assert(a.position.x == 500 && b.position.x == 519.5f && a.push_x == -4);
    b.position.x = 520;
    battle.ResolvePush();
    assert(!a.push_x && !b.push_x);

    // Facing and spatial order can disagree. Only one ordering subtracts
    // unscaled speed, which is observable under a non-unit movement scale.
    for (int sign = -1; sign <= 1; sign += 2) {
        PlaceForPush(a, 506 - sign * 6, 1, sign * 4);
        PlaceForPush(b, 506 + sign * 6, -1, sign * 2);
        a.movement_scale.x = 0.5f;
        b.movement_scale.x = 1.5f;
        a.recoil_x = static_cast<float>(-sign);
        b.recoil_x = static_cast<float>(-2 * sign);
        battle.ResolvePush();
        assert(a.push_x == (sign > 0 ? -2.25f : 4.25f));
        assert(b.push_x == (sign > 0 ? -2.75f : 1.75f));
    }

    for (int slot = 0; slot < 2; ++slot) {
        TestWallPush(battle, slot, 1);
        TestWallPush(battle, slot, -1);
    }
}

} // namespace
