#pragma once

namespace {

class StateObjects : public RoundObjects {
public:
    StateObjects() : calls(0) {}

    virtual CharacterObject* Create(CharacterObject* parent, Character* owner, short id,
                                    float x, float y, char direction, char layer,
                                    const float* parameters, int count) {
        assert(!parent && owner && count == 3);
        ++calls;
        this->id = id;
        this->x = x;
        this->y = y;
        this->direction = direction;
        this->layer = layer;
        for (int i = 0; i < 3; ++i) {
            values[i] = parameters[i];
        }
        return 0;
    }

    int calls;
    short id;
    float x;
    float y;
    char direction;
    char layer;
    float values[3];
};

class StateFighter : public Fighter {
public:
    StateFighter() {
        objects = new StateObjects;
        render_mode = kNormal;
        attack_frame->frame_flags = 0;
        hit_stop = 0;
        unknown_19c = 0;
        struck_by_melee = 0;
        story_immunity = 0;
        weather_healing = 0;
        weather_heal_bonus = 0;
        regen_time = 0;
        drain_weather = 0;
        limit_shown = 0;
        card_gain_lock = 0;
        distance_phase = 0;
        effect_time = effect_delay = 0;
        spawn_effect = false;
        speed_bonus = 0;
        guard_push = 0;
        armor_level = power_level = spirit_recovery_time = 0;
        grayscale_time = yellow_tint_time = rainbow_level = rainbow_time = 0;
    }

    StateObjects& Spawns() { return *static_cast<StateObjects*>(objects); }
};

void TestStateWeather() {
    StateFighter player, other;
    player.opponent = &other;
    other.opponent = &player;
    player.SetGroundHeight(0, kStageWidth - 1, 10);
    player.air_moves = 2;
    player.weather = 1;
    player.UpdateState();
    assert(!player.air_moves && player.spell_scale == 1.25f && player.skill_scale == 1);
    for (int i = 0; i < kStageWidth; ++i) {
        assert(g_GroundHeight[i] == 0);
    }
    player.action = 600;
    other.action = 689;
    player.weather = 2;
    player.UpdateState();
    assert(player.spell_scale == 1 && player.card_gain_scale == 0);
    assert(player.card_gain_lock == 119 && player.guard_escape_locked);
    other.action = 690;
    player.action = Character::kIdle;
    for (int i = 0; i < 119; ++i) {
        player.UpdateState();
        assert(!player.card_gain_scale && !player.guard_escape_locked);
    }
    player.UpdateState();
    assert(player.card_gain_scale == 2);

    player.weather = Character::kSkillChain;
    player.action = 499;
    player.UpdateState();
    for (int i = 0; i < 5; ++i) {
        assert(!player.skill_used[i]);
    }
    player.skill_used[2] = 1;
    player.skill_chain_count = 1;
    player.action = 500;
    player.UpdateState();
    assert(player.skill_used[2] && !player.skill_used[1] && player.skill_chain_count == 1);
    player.action = 599;
    player.UpdateState();
    assert(player.skill_used[2] && player.skill_chain_count == 1);
    player.action = 600;
    player.UpdateState();
    assert(!player.skill_used[2] && !player.skill_chain_count);
    player.action = Character::kIdle;
    player.weather = Character::kExtraAirMove;
    player.UpdateState();
    assert(player.horizontal_scale == 1.4f);
    for (int i = 0; i < 5; ++i) {
        assert(player.skill_used[i]);
    }

    player.weather = Character::kGrazeStrikes;
    player.UpdateState();
    assert(player.can_graze_strikes && !player.break_wrong_guard);
    player.weather = Character::kFastRepair;
    player.UpdateState();
    assert(!player.can_graze_strikes && player.break_wrong_guard);
    player.weather = 12;
    player.position.x = 200;
    player.direction = 1;
    other.position.x = 100;
    player.UpdateState();
    assert(!player.can_graze_strikes && !player.break_wrong_guard);
    assert(player.target_distance == 480 && other.recoil_x == 3);
    player.direction = -1;
    player.UpdateState();
    assert(other.recoil_x == -3);
    player.weather = 14;
    player.hp = 8000;
    other.action = Character::kFirstHit;
    g_WeatherTimer = 300;
    g_BattleFrame = 10;
    player.UpdateState();
    // x87 truncates 300 * 0.9f from just below 270.
    assert(player.hp == 8008 && g_WeatherTimer == 269);
    assert(player.weather_heal_bonus == 3 && other.weather_heal_bonus == 3);
    assert(player.Spawns().calls == 1 && player.Spawns().id == 1110);
    g_BattleFrame = 11;
    player.UpdateState();
    assert(player.Spawns().calls == 1 && player.hp == 8008);

    player.weather = 17;
    player.position.y = 750;
    player.hp = 20;
    player.UpdateState();
    assert(player.hp == 10 && player.card_gauge == 5 && player.attack_scale == 1.35f);
    player.action = Character::kFirstHit;
    player.UpdateState();
    assert(player.hp == 8 && player.card_gauge == 10);
    player.hp = 2;
    player.UpdateState();
    assert(player.hp == 1);
    g_BattleFrame = 0;
}

void TestStateItems() {
    StateFighter player, other;
    player.opponent = &other;
    player.grayscale_time = 2;
    player.spirit_recovery_time = 7;
    player.spirit = 985;
    player.UpdateState();
    assert(player.time_stop == 2 && other.render_mode == kGrayscale && player.spirit == 995);
    player.UpdateState();
    assert(!player.grayscale_time && other.render_mode == kNormal && player.spirit == 1000);

    player.yellow_tint_time = 2;
    player.UpdateState();
    assert(player.render_mode == kColor && player.stagger_scale == 0.5f);
    assert(!player.mode_color.blue && player.mode_color.red == player.mode_color.green);
    player.UpdateState();
    assert(player.render_mode == kNormal && !player.yellow_tint_time);

    player.rainbow_level = 3;
    player.rainbow_time = 2;
    player.action = 691;
    player.projectile_immunity = 3;
    const int colors[][3] = {
        {255, 0, 0}, {255, 255, 0}, {0, 255, 0}, {0, 255, 255}, {0, 0, 255}, {255, 0, 255}
    };
    for (int i = 0; i < 6; ++i) {
        g_BattleFrame = i * 10;
        player.UpdateState();
        assert(player.render_mode == kColor);
        assert(player.mode_color.red == colors[i][0]);
        assert(player.mode_color.green == colors[i][1]);
        assert(player.mode_color.blue == colors[i][2]);
        assert(player.strike_immunity == 1 && player.projectile_immunity == 3);
        assert(player.rainbow_time == 2);
    }
    player.action = Character::kIdle;
    player.UpdateState();
    assert(player.rainbow_time == 1 && player.horizontal_scale == 1.2f);
    player.UpdateState();
    assert(!player.rainbow_level && !player.rainbow_time && player.render_mode == kNormal);
    g_BattleFrame = 0;
}

void TestStateParticles() {
    StateFighter player, other;
    player.opponent = &other;
    player.spawn_effect = true;
    player.effect_time = 0;
    player.effect_delay = 0;
    player.direction = -1;
    player.position.y = 80;
    SeedRandom(75);
    int delay = 60 + RandomRange(60);
    float angle = static_cast<float>(RandomRange(360));
    float time = 90.0f + RandomRange(60);
    float dy = 25.0f - RandomRange(50);
    float x = player.position.x + RandomRange(100) - 50;
    SeedRandom(75);
    player.weather_immunity = 1;
    player.UpdateState();
    StateObjects& spawned = player.Spawns();
    assert(spawned.calls == 1 && spawned.id == 980);
    assert(spawned.direction == -1 && spawned.layer == (dy >= 0 ? -1 : 1));
    assert(spawned.x == x && spawned.y == player.position.y + dy);
    assert(spawned.values[0] == angle && spawned.values[1] == time && !spawned.values[2]);
    assert(player.effect_delay == delay && !player.spawn_effect);
    player.weather_immunity = 0;
    player.timer_524 = 30;
    player.UpdateState();
    assert(spawned.calls == 2 && spawned.id == 1260);
    assert(spawned.x > player.position.x - 100 && spawned.x <= player.position.x + 100);
    assert(spawned.y >= player.position.y + 100 && spawned.y < player.position.y + 250);
    player.hit_stop = 1;
    player.UpdateState();
    assert(spawned.calls == 2);
}

void TestStoryHover() {
    StateFighter player, other;
    player.opponent = &other;
    other.control_mode = Character::kStoryOpponent;
    player.airborne = true;
    player.input.horizontal = 1;
    player.input.vertical = -1;
    player.UpdateState();
    assert(!player.clamp_vertical && player.position.y == 6);
    assert(player.speed.x == 0.5f && player.speed.y == 0.5f);
    player.input.horizontal = player.input.vertical = 0;
    player.UpdateState();
    assert(player.speed.x == 0 && player.speed.y == 0);

    player.action = Character::kFirstHit;
    player.position.y = -601;
    player.speed.y = -10;
    player.UpdateState();
    assert(player.action == Character::kFalling && !player.speed.y);
    assert(player.story_immunity == 60 && player.limit == 100);
    player.limit_shown = 1;
    player.UpdateState();
    assert(player.strike_immunity == 2 && player.projectile_immunity == 2);
    assert(player.story_immunity == 59);
}

} // namespace
