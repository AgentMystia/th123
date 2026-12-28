#pragma once

namespace {

void CheckOpening(CBattleManager& battle);

struct FrameSample {
    unsigned short left;
    unsigned short right;
    bool shortcut;
    int horizontal;
    int vertical;
    unsigned attack;
    unsigned release;
    unsigned short history;
};

// Input words and the character's history use different direction masks.
// A held button stays in the file but only its first tick enters history.
const FrameSample samples[] = {
    { 0x018, 0x005, true,   1, -1, 1, 0, 0x012 },
    { 0x018, 0x005, false,  2, -2, 2, 0, 0x002 },
    { 0x004, 0x00a, false, -1,  1, 0, 2, 0x001 },
    { 0x030, 0x000, true,   0,  0, 1, 0, 0x130 },
    { 0x000, 0x000, false,  0,  0, 0, 1, 0x000 }
};

void CheckFrame(CBattleManager& battle, const FrameSample& sample) {
    Character& left = *battle.players[0];
    Character& right = *battle.players[1];
    assert(left.input.horizontal == sample.horizontal && right.input.vertical == sample.vertical);
    assert(left.input.buttons[0] == sample.attack && left.released[0] == sample.release);
    assert(left.history.back() == sample.history && pressed[DIK_F1] == sample.shortcut);
}

// Supply the HUD cue, knockout and recovery events at fixed points. The
// dispatcher decides which ticks sample input and which ticks only run the
// camera, HUD and environment. Each pass starts from the intro at frame 0.
enum { kDuelTicks = 61 + 2 * (2 + 6) + 121 + 361, kDuelInputs = 2 * 8 + 31 + 226 };

void RunDuel(CBattleManager& battle, FrameHud& hud, bool playback) {
    Replay& replay = *CurrentReplay();
    Character& left = *battle.players[0];
    Character& right = *battle.players[1];
    controls.Clear();
    const FrameSample neutral = { 0, 0, false, 0, 0, 0, 0, 0 };
    int inputs = 0;
    for (int tick = 0; tick < kDuelTicks; ++tick) {
        int phase = battle.phase;
        unsigned frame = battle.phase_frame + 1;
        hud.cue = phase == battle.kRoundStart && frame == 2;
        if (phase == battle.kFight && frame == 6)
            battle.KnockOut(&left);
        if (phase == battle.kRoundEnd && frame == 121) {
            left.knocked_out = false;
            left.round_ready = true;
        }
        const FrameSample& sample = phase == battle.kFight && frame <= 5 ? samples[frame - 1] : neutral;
        if (!playback) {
            pressed[DIK_F1] = sample.shortcut;
            replay.sources[0]->input = sample.left;
            replay.sources[1]->input = sample.right;
        } else {
            assert(!replay.Finished());
        }
        int status = battle.Update();
        assert(status == (playback && tick + 1 == kDuelTicks ? 2 : 0));
        assert(g_BattleFrame == tick + 1);
        if (phase == battle.kFight) {
            CheckFrame(battle, sample);
            assert(g_PracticeSettings->health == (frame <= 3));
        }
        if (phase == battle.kRoundEnd)
            assert(right.round_score == 1 && !left.hold_down);
        if (phase == battle.kMatchEnd)
            assert(right.round_score == 2 && left.hold_down);

        bool sample_input = phase != battle.kIntro;
        if (phase == battle.kRoundEnd && frame <= 120)
            sample_input = frame % 4 == 0;
        if (phase == battle.kMatchEnd && frame <= 180)
            sample_input = frame % 4 == 0;
        if (sample_input) {
            if (!playback) {
                unsigned short keys = sample.shortcut ? 0x8000 : 0;
                assert(replay.current->inputs.at(2 * inputs) == (sample.left | keys));
                assert(replay.current->inputs.at(2 * inputs + 1) == sample.right);
            }
            ++inputs;
        }
        int remaining = playback ? kDuelInputs - inputs : inputs;
        assert(replay.current->inputs.size() == 2 * remaining);
        calls.clear();
    }
    assert(inputs == kDuelInputs && right.round_score == 2 && !left.round_score);
    assert(battle.phase == (playback ? battle.kMatchEnd : battle.kResults));
    assert(g_WeatherTimer == 12 && battle.round_index == 2);
}

void TestRecordAndPlay(CBattleManager& battle, FrameHud& hud, MatchSetup& match) {
    Replay& replay = *CurrentReplay();
    assert(replay.header.mode == kVersusPlayerMode && replay.current->inputs.empty());
    int reward_count = random_rewards;
    RunDuel(battle, hud, false);
    int forecast = g_ForecastId;

    // The test runner gives this executable a private working directory.
    const char* path = "replay/versus.rep";
    replay.Save(path);
    assert(replay.header.count == 1 && replay.header.players == 3);
    replay.sources[0] = replay.sources[1] = 0;
    replay.current->inputs.clear();
    assert(replay.Load(path));
    assert(remove(path) == 0);
    match.difficulty = match.stage = match.music = -1;
    match.seed = 0;
    match.players[1].deck.clear();
    g_ReplayMode = 2;
    battle.Load(&match);
    CheckOpening(battle);
    assert(match.seed == 123 && match.players[1].deck.size() == 1);
    assert(match.players[1].deck.front() == 201);
    assert(match.players[0].controller == replay.PlaybackController(0));
    assert(match.players[1].controller == replay.PlaybackController(1));

    assert(random_rewards == reward_count);
    RunDuel(battle, hud, true);
    assert(g_ForecastId == forecast && replay.Finished());
    g_ReplayMode = 0;
}

void TestPracticeRecording(CBattleManager& battle, PracticeSettings& practice) {
    CInputManagerEx& right = *battle.players[1]->input_device->manager;
    g_GameMode = kPracticeMode;
    practice.stance = practice.kManual;
    practice.recording.push_back(123);
    pressed[DIK_F5] = true;
    practice.HandleShortcuts();
    pressed[DIK_F5] = false;
    assert(practice.recording_mode == PracticeSettings::kRecord &&
           practice.recording.empty() && !right.playback);

    // Substitute a deterministic controller. A hit suppresses card actions
    // while leaving the two extra practice keys in the recorded word.
    right.playback = true;
    battle.players[0]->action = Character::kFirstHit;
    pressed[DIK_F2] = true;
    right.input = kInputLeft;
    battle.UpdateInputs();
    pressed[DIK_F2] = false;
    pressed[DIK_F3] = true;
    right.input = kInputRight;
    battle.UpdateInputs();
    pressed[DIK_F3] = false;
    assert(practice.recording.size() == 2);
    assert(practice.recording[0] == (kInputLeft | 0x4000));
    assert(practice.recording[1] == (kInputRight | 0x2000));

    pressed[DIK_F7] = true;
    practice.HandleShortcuts();
    pressed[DIK_F7] = false;
    assert(practice.recording_mode == PracticeSettings::kPlayback && right.playback && !right.input);
    for (int i = 0; i < 5; ++i) {
        battle.UpdateInputs();
        assert(practice.recording_frame == i % 2 + 1);
        assert(right.held.horizontal == (i % 2 ? 1 : -1));
        assert(pressed[DIK_F2] == !(i % 2) && pressed[DIK_F3] == (i % 2 != 0));
    }
    pressed[DIK_F2] = false;
    pressed[DIK_F6] = true;
    practice.HandleShortcuts();
    pressed[DIK_F6] = false;
    assert(!practice.recording_mode && !right.playback);
    practice.Reset();
    assert(!practice.recording_frame && practice.recording.size() == 2);
    battle.players[0]->action = 0;
}

} // namespace
