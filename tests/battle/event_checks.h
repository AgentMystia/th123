#pragma once

namespace {

int stage_track_requests;

} // namespace

void PlayStageTrack(const char* path) {
    assert(strcmp(path, "data/bgm/st05.ogg") == 0);
    ++stage_track_requests;
}

namespace {

class StoryActor : public Fighter {
public:
    StoryActor() : last_custom_event(0) {}

    virtual bool HandleCustomEvent(int id) {
        last_custom_event = id;
        return id < 0;
    }

    using Fighter::SetSequence;
    virtual void SetSequence(short index) { sequence = index; }

    int last_custom_event;
};

void TestCommonEvents() {
    StoryActor actor;
    assert(actor.HandleEvent(-1) && actor.last_custom_event == -1);
    assert(!actor.HandleEvent(155) && actor.last_custom_event == 155);
    assert(!actor.HandleEvent(100));
    assert(actor.position.x == kStageWidth && actor.action == Character::kStoryIdle);
    assert(!actor.HandleEvent(202));

    actor.action_data[0] = -15;
    assert(!actor.HandleEvent(150));
    assert(actor.action == 799 && g_Camera.lock_x && g_Camera.lock_y && g_Camera.lock_scale);
    assert(g_Camera.fixed_position.x == 640 && g_Camera.fixed_position.y == -15);
    assert(g_Camera.fixed_scale == 1);
    assert(!actor.HandleEvent(151) && actor.action == 790);
    assert(actor.HandleEvent(202));
    actor.return_to_idle = 0;
    actor.skip_wakeup = false;
    assert(!actor.HandleEvent(152) && actor.return_to_idle == 1);
    assert(!actor.HandleEvent(154) && actor.skip_wakeup);

    const int frames[] = {60, -60, 60, -180, 15, -15, 15, -15, 180};
    for (int i = 0; i < 9; ++i) {
        assert(!actor.HandleEvent(160 + i));
        bool black = i == 0 || i == 1 || i == 4 || i == 5;
        assert(g_ScreenFade.color == (black ? 0xff000000 : 0xffffffff));
        float speed = 1.0f / frames[i];
        assert(g_ScreenFade.speed == speed);
    }
    assert(!actor.HandleEvent(170) && actor.spawn_effect);
    assert(actor.effect_delay == 0 && actor.effect_time == 120);
    assert(!actor.HandleEvent(171) && !actor.spawn_effect);

    g_GroundHeight[480] = 19;
    g_GroundHeight[800] = 37;
    actor.speed.x = 8;
    actor.speed.y = 6;
    assert(!actor.HandleEvent(204));
    assert(actor.position.x == 480 && actor.position.y == 19 && actor.direction == 1);
    assert(!actor.speed.x && !actor.speed.y && actor.action == Character::kIdle);
    assert(!actor.HandleEvent(202));
    actor.sequence = 2;
    assert(actor.HandleEvent(200));
    assert(!actor.HandleEvent(205));
    assert(actor.position.x == 800 && actor.position.y == 37 && actor.direction == -1);
    assert(actor.action == Character::kLastDown && actor.sequence == 2);
    assert(!actor.HandleEvent(200));
    assert(!actor.HandleEvent(201) && actor.sequence == 3);
    assert(actor.HandleEvent(200));

    for (int id = 203; id <= 206; id += 3) {
        actor.flag_868 = true;
        actor.clamp_horizontal = actor.clamp_vertical = false;
        for (int i = 0; i < 6; ++i) {
            actor.counters[i] = 12;
        }
        assert(!actor.HandleEvent(id));
        assert(actor.action == (id == 203 ? Character::kIdle : Character::kStoryIdle));
        assert(actor.clamp_horizontal && actor.clamp_vertical && !actor.flag_868);
        for (int i = 0; i < 6; ++i) {
            assert(actor.counters[i] == 0);
        }
    }
    actor.knocked_out = actor.flag_868 = true;
    actor.round_ready = false;
    assert(!actor.HandleEvent(210) && !actor.knocked_out && !actor.flag_868 && actor.round_ready);
    assert(actor.last_custom_event == 155);
    g_GroundHeight[480] = g_GroundHeight[800] = 0;
    g_Camera = kEmptyCamera;
    g_ScreenFade = ScreenFade();
}

void TestStageEvents() {
    StoryActor actor;
    BackgroundManager background;
    WeatherManager weather;
    g_BackgroundManager = &background;
    weather.current_sky = -1;
    weather.weather = 0;
    const int stages[] = {5, 10, 0};
    for (int i = 0; i < 3; ++i) {
        g_StageId = 6;
        weather.skies[stages[i]].push_back(-1);
        actor.SetBackgroundOffset(-15, 25);
        assert(!actor.HandleEvent(180 + i));
        assert(!background.offset.x && !background.offset.y);
        assert(g_StageId == stages[i] && !capture.fade_frames && capture.async_stage);
        assert(stage_track_requests == i + 1);
        actor.SetBackgroundOffset(100, 20);
        assert(!actor.HandleEvent(180 + i));
        assert(!background.offset.x && !background.offset.y);
        assert(stage_track_requests == i + 1);
    }
    g_BackgroundManager = 0;
    g_WeatherManager = 0;
}

} // namespace
