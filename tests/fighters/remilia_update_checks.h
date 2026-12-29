#pragma once

namespace {

void PrepareRemilia(Remilia& fighter) {
    Prepare(fighter);
    fighter.auxiliary_textures.assign(8, 0);
    fighter.objects->ClearObjects();
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.direction = 1;
    fighter.hp = 8000;
    fighter.spirit = 1000;
    fighter.skill_chain_count = 0;
    fighter.card_gauge = 0;
    fighter.card_gain_scale = 1;
    fighter.skill_scale = 1;
    fighter.recharge_delay = 0;
}

void TestRemiliaDrainTimer() {
    Setup setup(kRemilia);
    Remilia fighter(&setup);
    PrepareRemilia(fighter);
    EffectTrace effects;
    fighter.SetAction(608);
    BeforeNextFrame(fighter, 4);
    fighter.Update();
    assert(fighter.objects->Active().size() == 1);
    assert(fighter.objects->Active().front()->action == 858);
    assert(fighter.drain_time == 600);
    assert(fighter.background_time == 2 && fighter.background_index == 6);
    fighter.Update();
    assert(fighter.drain_time == 600 && fighter.objects->Active().size() == 1);

    // The timer runs before hit stop, but the animation and spell do not.
    fighter.defense_scale = 1;
    fighter.life_drain = 0;
    fighter.hit_stop = 1;
    const short frozen = fighter.frame_time;
    fighter.Update();
    assert(fighter.drain_time == 599 && fighter.frame_time == frozen);
    assert(fighter.defense_scale == 1.2f && fighter.life_drain == 0.75f);
    fighter.drain_time = 1;
    fighter.life_drain = 0;
    fighter.Update();
    assert(!fighter.drain_time && fighter.life_drain == 0.75f);

    fighter.time_stop = 1;
    fighter.hit_stop = 0;
    fighter.drain_time = 300;
    fighter.Update();
    assert(fighter.drain_time == 299 && fighter.frame_time == frozen);
    fighter.SetAction(600);
    fighter.Update();
    assert(!fighter.drain_time);
    fighter.SetAction(Character::kIdle);
    fighter.drain_time = 12;
    fighter.hp = 0;
    fighter.Update();
    assert(!fighter.drain_time);
}

void TestRemiliaGuards() {
    Setup setup(kRemilia);
    Remilia fighter(&setup);
    PrepareRemilia(fighter);
    fighter.hit_stop = 1;
    fighter.direction = -1;
    const int actions[] = {150, 154, 158};
    const int x[] = {605, 585, 555};
    const int y[] = {95, 55, 90};
    for (int i = 0; i < 3; ++i) {
        fighter.SetAction(actions[i]);
        fighter.guard_effect_active = 0;
        fighter.Update();
        fighter.Update();
        assert(fighter.objects->Active().size() == static_cast<unsigned>(i + 1));
        const CharacterObject& guard = *fighter.objects->Active().back();
        assert(fighter.guard_effect_active && guard.action == 998);
        assert(guard.position.x == x[i] && guard.position.y == y[i]);
    }
}

void TestRemiliaStoryDashes() {
    Setup setup(kRemilia);
    Remilia fighter(&setup);
    PrepareRemilia(fighter);
    EffectTrace effects;
    // These two story commands retain their animation above a ledge.
    for (int action = 707; action <= 708; ++action) {
        fighter.SetAction(action);
        fighter.position.y = 200;
        fighter.speed.y = 0;
        fighter.sequence_time = 1;
        fighter.Update();
        assert(fighter.sequence_time == 2 && fighter.action == action);
    }
}

#ifndef TH123_MATCH_RETAIL_LAYOUT
void TestRemiliaDashShot() {
    // This animation has no ordinary input command. Enter it directly to
    // check all three parameters in the regular build.
    Setup setup(kRemilia);
    Remilia fighter(&setup);
    PrepareRemilia(fighter);
    fighter.SetAction(408);
    BeforeNextFrame(fighter, 5);
    fighter.Update();
    assert(fighter.objects->Active().size() == 1);
    const CharacterObject& shot = *fighter.objects->Active().front();
    assert(shot.action == 825 && shot.position.x == 746 && shot.position.y == 103);
    assert(!shot.parameters[0] && !shot.parameters[1] && !shot.parameters[2]);
}
#endif

void TestRemiliaArc(bool heavy, bool charged) {
    Setup setup(kRemilia);
    Remilia fighter(&setup);
    Remilia target(&setup);
    PrepareRemilia(fighter);
    PrepareRemilia(target);
    EffectTrace effects;
    fighter.opponent = &target;
    target.position.x = 800;
    target.position.y = 250;
    fighter.SetAction(heavy ? 531 : 530);
    fighter.skill_levels[9] = 2;
    fighter.charging = 1;
    if (charged) {
        fighter.input.buttons[heavy ? 2 : 1] = 1;
        BeforeNextFrame(fighter, 10);
        fighter.Update();
        assert(fighter.sequence == 1 && fighter.objects->Active().empty());
        effects.Check(fighter, 62, 500, 160, 1);
        BeforeNextFrame(fighter, 3);
    } else {
        BeforeNextFrame(fighter, 12);
    }
    fighter.Update();
    const std::list<CharacterObject*>& shots = fighter.objects->Active();
    assert(shots.size() == (charged ? 6u : 3u));
    int index = 0;
    for (std::list<CharacterObject*>::const_iterator it = shots.begin();
         it != shots.end(); ++it, ++index) {
        const CharacterObject& shot = **it;
        assert(shot.action == 817);
        assert(shot.parameters[0] == (heavy ? -35 : -15) - index * 6);
        assert(shot.parameters[1] == 42 && shot.parameters[2] == 0);
#ifndef TH123_MATCH_RETAIL_LAYOUT
        assert(shot.parameters[3] == 0);
#endif
    }
    assert(fighter.skill_index == 9 && fighter.collision == AttackObject::kHitContact);
    assert(fighter.spirit == 800 && fighter.card_gauge == 50 && fighter.recharge_delay == 120);
}

void TestRemiliaHighJumps() {
    static const struct {
        short action;
        float x;
        float y;
        float gravity;
    } cases[] = {
        {208,   0, 23.0f, 1.0f},
        {209,  14, 17.5f, 0.9f},
        {210, -14, 17.5f, 0.9f},
        {211,   3, 23.0f, 1.0f},
        {212,  14, 17.5f, 0.9f},
        {220,   0, 22.5f, 0.85f},
        {221,  14, 17.5f, 0.9f},
        {222, -14, 17.5f, 0.9f}
    };
    Setup setup(kRemilia);
    Remilia fighter(&setup);
    PrepareRemilia(fighter);
    EffectTrace effects;
    fighter.horizontal_scale = 1;
    fighter.speed_bonus = 0;
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        fighter.SetAction(cases[i].action);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.action == cases[i].action && fighter.sequence == 1);
        assert(fighter.speed.x == cases[i].x && fighter.speed.y == cases[i].y);
        assert(fighter.gravity.y == cases[i].gravity);
        fighter.position.y = 0;
        fighter.speed.y = -1;
        fighter.airborne = false;
        fighter.Update();
        assert(fighter.action == Character::kLand);
        assert(!fighter.speed.x && !fighter.speed.y && !fighter.gravity.y);
    }
}

void TestRemiliaRush() {
    Setup setup(kRemilia);
    Remilia fighter(&setup);
    PrepareRemilia(fighter);
    EffectTrace effects;
    fighter.SetAction(505);
    fighter.input.horizontal = 1;
    fighter.input.buttons[1] = 1;
    fighter.skill_commands = 6;
    BeforeNextFrame(fighter, 7);
    fighter.Update();
    assert(fighter.action == 505 && fighter.sequence == 1);
    assert(fighter.history.front() == 0x22 && fighter.history.back() == 0x22);

    // Matching both follow-ups takes the lower branch first.
    BeforeNextFrame(fighter, 7);
    fighter.Update();
    assert(fighter.action == 505 && fighter.sequence == 2);
    BeforeNextFrame(fighter, 6);
    fighter.Update();
    assert(fighter.sequence == 4 && fighter.frame == 0);
    assert(fighter.objects->Active().empty());
    BeforeNextFrame(fighter, 1);
    fighter.Update();
    assert(fighter.objects->Active().size() == 1);
    assert(fighter.objects->Active().front()->action == 811 && fighter.speed.x == 20);
    assert(fighter.objects->Active().front()->parameters[2] == 2);

    fighter.SetAction(505);
    fighter.SetSequence(1);
    fighter.skill_commands = 4;
    BeforeNextFrame(fighter, 7);
    fighter.Update();
    assert(fighter.action == 505 && fighter.sequence == 3);
    fighter.SetAction(505);
    fighter.skill_commands = 0;
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.action == Character::kIdle);
}

void TestRemiliaBite(bool heavy, int level, int weather, int damage, float drain) {
    TestBattle battle;
    g_BattleManager = &battle;
    Setup setup(kRemilia);
    Remilia fighter(&setup);
    Remilia target(&setup);
    PrepareRemilia(fighter);
    PrepareRemilia(target);
    EffectTrace effects;
    fighter.opponent = &target;
    target.opponent = &fighter;
    target.position.x = 800;
    fighter.SetAction(heavy ? 551 : 550);
    fighter.skill_levels[10] = static_cast<char>(level);
    fighter.weather = weather;
    fighter.collision = AttackObject::kHitContact;
    fighter.Update();
    assert(fighter.sequence == 1 && fighter.position.x == 750 && target.action == 100);
    assert(target.hit_stop == 600 && !fighter.speed.x && !fighter.speed.y);

    impact.attacker = &fighter;
    impact.target = &target;
    impact.hits = 0;
    impact.base_damage = 0;
    fighter.SetSequence(2);
    fighter.sequence_time = 88;
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.life_drain == drain);
    assert(impact.base_damage == 10 + level && !impact.hits && impact.rate == 1000);
    fighter.Update();
    assert(fighter.sequence == 3 && !impact.hits);
    BeforeNextFrame(fighter, 2);
    fighter.Update();
    assert(impact.base_damage == damage && impact.hits == 1 && impact.rate == 850);
    assert(target.action == 74 && target.hit_stop == 5 && target.limit == 100);
    assert(target.knockback.x == 24.5f && target.knockback.y == 12.5f);
    assert(fighter.speed.x == -12 && fighter.speed.y == 12.5f && fighter.gravity.y == 0.75f);
    g_BattleManager = 0;
}

void TestRemiliaOrbit() {
    Setup setup(kRemilia);
    Remilia fighter(&setup);
    PrepareRemilia(fighter);
    fighter.SetAction(710);
    fighter.SetSequence(1);
    fighter.action_values[0] = 0;
    fighter.action_values[2] = 145;
    g_Difficulty = 1;
    fighter.Update();
    const std::list<CharacterObject*>& orbit = fighter.objects->Active();
    assert(fighter.action_values[2] == 90 && fighter.action_values[0] == 1);
    assert(orbit.size() == 2);
    assert(orbit.front()->action == 900 && orbit.back()->action == 900);
    // Only the first pair includes a second familiar aimed along the center.
    assert(orbit.front()->parameters[0] == 45 && orbit.front()->parameters[2] == 1);
    assert(orbit.back()->parameters[0] == 90 && orbit.back()->parameters[2] == 0);
    fighter.sequence_time = 14;
    fighter.Update();
    assert(orbit.size() == 2);
    fighter.Update();
    assert(fighter.action_values[0] == 2 && orbit.size() == 3);
    assert(orbit.back()->parameters[0] == 135 && orbit.back()->parameters[2] == 1);
    fighter.sequence_time = 30;
    fighter.Update();
    assert(orbit.size() == 3);
    fighter.sequence_time = 120;
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.sequence_time == 0);
    fighter.sequence_time = 60;
    fighter.Update();
    assert(fighter.sequence == 3);
}

void TestRemiliaCrossingRush(int action) {
    Setup setup(kRemilia);
    Remilia fighter(&setup);
    PrepareRemilia(fighter);
    fighter.skill_levels[8] = 1;
    fighter.SetAction(action);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.skill_index == 8 && fighter.sequence == 1);
    assert(fighter.speed.x == 25 && fighter.direction == (action == 510 ? -1 : 1));
    assert(fighter.objects->Active().size() == 8);
    fighter.collision = AttackObject::kBlocked;
    fighter.collision_limit = 0;
    fighter.Update();
    assert(fighter.action == action && fighter.sequence == 2 && fighter.speed.x == 15);
    assert(fighter.collision == AttackObject::kNoContact && fighter.collision_limit == 1);
    BeforeNextSequence(fighter, 3);
    fighter.Update();
    assert(fighter.action == Character::kIdle);
}

void TestRemiliaMist(int difficulty, int trails, int incoming, int cloud) {
    Setup setup(kRemilia);
    Remilia fighter(&setup);
    Remilia target(&setup);
    PrepareRemilia(fighter);
    PrepareRemilia(target);
    fighter.opponent = &target;
    target.position.x = 225;
    target.position.y = 315;
    fighter.SetAction(730);
    BeforeNextSequence(fighter, 1);
    g_Difficulty = difficulty;
    fighter.Update();
    assert(fighter.speed.x == 12 && fighter.speed.y == 18);
    fighter.sequence_time = 60;
    fighter.channels.alpha = 11;
    fighter.Update();
    const std::list<CharacterObject*>& particles = fighter.objects->Active();
    assert(fighter.channels.alpha == 1 && particles.size() == static_cast<unsigned>(trails));
    fighter.Update();
    assert(fighter.channels.alpha == 255 && fighter.sequence == 3);
    assert(!fighter.speed.x && !fighter.speed.y);
    fighter.objects->ClearObjects();
    fighter.sequence_time = 45;
    fighter.Update();
    assert(fighter.position.x == 225 && fighter.position.y == 315);
    assert(particles.size() == static_cast<unsigned>(incoming));
    for (std::list<CharacterObject*>::const_iterator it = particles.begin();
         it != particles.end(); ++it) {
        const CharacterObject& shot = **it;
        assert(shot.action == 902 && shot.parameters[2] == 1);
        assert(shot.parameters[1] >= 18 && shot.parameters[1] < 30);
    }
    fighter.objects->ClearObjects();
    fighter.sequence_time = 85;
    fighter.Update();
    assert(fighter.sequence == 4 && particles.size() == static_cast<unsigned>(cloud + 12));
    int i = 0;
    for (std::list<CharacterObject*>::const_iterator it = particles.begin();
         it != particles.end(); ++it, ++i) {
        const int layer = i < cloud ? 5 : i < cloud + 3 ? 2 : i < cloud + 4 ? 4 : 3;
        assert((*it)->parameters[2] == layer);
    }
}

void TestRemiliaStorm(int difficulty, int rays, int sparks) {
    Setup setup(kRemilia);
    Remilia fighter(&setup);
    PrepareRemilia(fighter);
    fighter.SetAction(741);
    fighter.SetSequence(2);
    fighter.position.x = 840;
    fighter.position.y = 300;
    fighter.direction = -1;
    fighter.speed.y = 2;
    fighter.gravity.y = 0.5f;
    fighter.action_data[0] = 0;
    fighter.action_data[1] = 59;
    g_Difficulty = difficulty;
    fighter.Update();
    assert(fighter.speed.x == 10 && fighter.speed.y == 1);
    assert(!fighter.action_data[0] && fighter.action_data[1] == 60);
    fighter.sequence_time = 60;
    fighter.Update();
    const std::list<CharacterObject*>& objects = fighter.objects->Active();
    assert(fighter.action_data[0] == 1 && fighter.action_data[1] == 1);
    assert(objects.size() == static_cast<unsigned>(rays + 2));
    assert(objects.front()->parameters[2] == 7);
    std::list<CharacterObject*>::const_iterator it = objects.begin();
    ++it;
    assert((*it)->parameters[2] == 5);
    ++it;
    const float first = (*it)->parameters[0];
    int ray = 0;
    for (; it != objects.end(); ++it, ++ray) {
        assert((*it)->parameters[0] == first + 360 / rays * ray);
        assert(!(*it)->parameters[1] && !(*it)->parameters[2]);
    }

    fighter.objects->ClearObjects();
    fighter.sequence_time = 91;
    fighter.action_data[1] = 90;
    fighter.Update();
    assert(fighter.action_data[0] == 2 && fighter.action_data[1] == 1);
    assert(objects.size() == static_cast<unsigned>(sparks + 3));
    assert(objects.front()->parameters[2] == 6 && objects.back()->parameters[2] == 3);
    fighter.action_data[1] = 30;
    fighter.Update();
    assert(!fighter.action_data[0] && !fighter.action_data[1]);
}

void TestRemiliaUpdate() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    TestRemiliaDrainTimer();
    TestRemiliaGuards();
    TestRemiliaHighJumps();
    TestRemiliaRush();
    TestRemiliaCrossingRush(510);
    TestRemiliaCrossingRush(511);
    TestRemiliaStoryDashes();
#ifndef TH123_MATCH_RETAIL_LAYOUT
    TestRemiliaDashShot();
#endif
    TestRemiliaArc(false, false);
    TestRemiliaArc(false, true);
    TestRemiliaArc(true, false);
    TestRemiliaArc(true, true);
    TestRemiliaBite(false, 2, Character::kNoWeather, 120, 0.65f);
    TestRemiliaBite(true, 4, Character::kFastRecharge, 375, 0.8f);
    const int difficulty = g_Difficulty;
    TestRemiliaOrbit();
    TestRemiliaMist(0, 1, 10, 0);
    TestRemiliaMist(1, 2, 10, 12);
    TestRemiliaMist(2, 1, 15, 18);
    TestRemiliaMist(3, 1, 20, 25);
    TestRemiliaStorm(0, 6, 8);
    TestRemiliaStorm(1, 8, 12);
    TestRemiliaStorm(2, 10, 20);
    TestRemiliaStorm(3, 12, 30);
    g_Difficulty = difficulty;
    g_BackgroundManager = 0;
}

} // namespace
