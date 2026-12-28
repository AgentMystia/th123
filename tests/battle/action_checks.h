#pragma once

namespace {

// Use the real action timers with one synthetic frame per sequence. The
// sequence limit models the end of a pattern without loading PAT textures.
class ActionFighter : public StateFighter {
public:
    ActionFighter() : sequences(4) {
        sequence = frame = frame_time = sequence_time = 0;
        duration = 60;
        weather_bounce = 0;
        center_x = center_y = 0;
        memset(action_data, 0, sizeof(action_data));
        SetGroundHeight(0, kStageWidth - 1, 0);
    }

    virtual bool NextFrame() { return true; }

    virtual void SetSequence(short index) {
        sequence = index;
        frame = frame_time = sequence_time = 0;
    }

    virtual bool NextSequence() {
        if (sequence + 1 >= sequences) {
            return true;
        }
        SetSequence(sequence + 1);
        return false;
    }

    short sequences;
};

void TestCommonSlides() {
    ActionFighter player;
    player.action = 50;
    player.speed.x = -3.5f;
    player.UpdateCommonAction();
    assert(player.speed.x == -0.5f && player.frame_time == 1);
    player.UpdateCommonAction();
    assert(player.speed.x == 0 && player.sequence_time == 2);

    player.action = 55;
    player.speed.x = 2;
    player.UpdateCommonAction();
    assert(player.speed.x == 0);
    player.speed.x = 1;
    player.UpdateCommonAction();
    assert(player.speed.x == -0.5f);

    player.action = 53;
    player.position.x = 0;
    player.speed.x = -9.5f;
    player.UpdateCommonAction();
    assert(player.speed.x == -8 && !player.action_data[1]);
    player.speed.x = -10;
    g_Camera.shake_amplitude = 0;
    player.UpdateCommonAction();
    assert(player.speed.x == 8.5f && player.action_data[1] == 1);
    assert(capture.sound == 22 && g_Camera.shake_amplitude == 2);
    player.UpdateCommonAction();
    assert(player.speed.x == 7.75f);

    player.action = 154;
    player.duration = 1;
    player.sequences = 1;
    player.UpdateCommonAction();
    assert(player.action == Character::kCrouching);
}

void TestCommonAirHit() {
    ActionFighter player;
    player.action = 71;
    player.speed.y = 4;
    player.gravity.y = 0.5f;
    player.action_data[0] = 2;
    player.UpdateCommonAction();
    assert(player.speed.y == 3 && player.action_data[0] == 1);
    player.SetSequence(1);
    player.speed.y = 1.5f;
    player.UpdateCommonAction();
    assert(player.sequence == 2 && player.speed.y == 1.5f);

    player.SetGroundHeight(0, kStageWidth - 1, 10);
    player.position.y = 8;
    player.speed.x = -8.75f;
    player.speed.y = -4.25f;
    player.weather = 18;
    player.weather_bounce = 1;
    g_WeatherTimer = 301;
    g_Camera.shake_amplitude = 0;
    player.UpdateCommonAction();
    assert(player.action == 89 && player.position.y == 10);
    assert(!player.speed.x && !player.speed.y && !player.gravity.y);
    assert(player.action_data[0] == -800 && player.action_data[1] == -400);
    assert(g_WeatherTimer == 225 && g_Camera.shake_amplitude == 5 && capture.sound == 22);

    player.SetSequence(0);
    player.duration = 1;
    player.UpdateCommonAction();
    assert(player.sequence == 1 && player.gravity.y == 0.25f);
    assert(player.speed.x == -2 && player.speed.y == 1);

    player.action = 73;
    player.SetSequence(0);
    player.speed.x = 0;
    player.UpdateCommonAction();
    assert(player.sequence == 3);
    player.SetSequence(0);
    player.speed.x = -1;
    player.UpdateCommonAction();
    assert(player.sequence == 2);
}

void TestCommonWakeup() {
    ActionFighter player;
    player.action = 98;
    player.weather = 15;
    player.hp = 49;
    g_WeatherTimer = 11;
    player.UpdateCommonAction();
    assert(player.hp == 1 && g_WeatherTimer == 1);
    player.UpdateCommonAction();
    assert(player.hp == 1 && g_WeatherTimer == 1);

    player.weather = Character::kNoWeather;
    player.input.horizontal = 1;
    player.direction = -1;
    player.UpdateCommonAction();
    assert(player.action_data[0] == 0);
    player.input.buttons[3] = 1;
    player.UpdateCommonAction();
    assert(player.action_data[0] == 2);
    player.input.horizontal = -1;
    player.duration = player.sequences = 1;
    player.UpdateCommonAction();
    assert(player.action == 197 && player.action_data[0] == 1);
    assert(player.action_changes == 2);

    player.action = 99;
    player.SetSequence(3);
    player.channels.alpha = 4;
    player.shadow = true;
    player.UpdateCommonAction();
    assert(player.channels.alpha == 1 && !player.shadow);
    player.UpdateCommonAction();
    assert(!player.channels.alpha);
}

void TestCommonItemUpdates() {
    ActionFighter player, other;
    player.opponent = &other;
    player.action = 691;
    player.action_data[0] = 7;
    player.duration = 1;
    player.UpdateCommonAction();
    StateObjects& objects = player.Spawns();
    assert(objects.calls == 3 && objects.id == 1007 && objects.y == 125);
    assert(objects.values[0] == -165 && objects.values[1] == 16 && objects.values[2] == 1);
    assert(objects.direction == 1 && objects.layer == 1);

    player.action_data[0] = 2;
    player.sequences = 2;
    player.UpdateCommonAction();
    assert(player.action == Character::kIdle && objects.calls == 4 && objects.id == 1002);
    assert(objects.x == 640 && objects.y == 480 && objects.layer == -2);
    assert(player.grayscale_time == 50 && player.pending_time_stop == 2 && capture.sound == 73);

    player.action = 698;
    player.SetSequence(2);
    player.duration = 60;
    player.collision = 7;
    player.action_data[0] = 0;
    player.card_gauge = 600;
    other.card_gauge = 700;
    other.control_mode = Character::kStoryOpponent;
    player.UpdateCommonAction();
    assert(other.card_gauge == 700 && !player.action_data[0]);
    other.control_mode = 0;
    player.UpdateCommonAction();
    assert(other.card_gauge == 200 && player.card_gauge == 600 && player.action_data[0] == 1);
    player.UpdateCommonAction();
    assert(other.card_gauge == 200 && player.action_data[0] == 1);
}

void TestStoryEntry() {
    ActionFighter player;
    player.action = 796;
    player.position.x = 350;
    player.preserve_speed = 1;
    player.duration = 1;
    player.UpdateCommonAction();
    assert(!player.preserve_speed && player.action_values[0] == 450);
    assert(player.speed.x == 5 && player.speed.y == 11.5f && player.gravity.y > 0.25f);
    player.speed.y = 0;
    player.UpdateCommonAction();
    assert(player.sequence == 4 && player.position.x == 800 && player.direction == -1);
    assert(!player.speed.x && !player.speed.y && capture.sound == 30);
    player.UpdateCommonAction();
    assert(player.action == Character::kStoryIdle);

    player.action = 799;
    player.SetSequence(2);
    player.speed.y = -1;
    player.UpdateCommonAction();
    assert(player.sequence == 4 && player.position.x == 480 && player.direction == 1);
    player.UpdateCommonAction();
    assert(player.action == 789);
}

} // namespace
