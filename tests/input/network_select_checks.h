#pragma once

#include "../support/session_fixture.h"
#include "versus_checks.h"

struct SelectionSession : SessionFixture {
    SelectionSession()
        : entries(0), polls(0), frames(0), submissions(0), finishes(0), reads(0),
          delays(0), ready(false), accepted(false), disconnected(false) {
        standalone = true;
        selected_input = NULL;
        source_input = &g_KeyboardInput;
    }

    virtual bool EnterScene(int scene) {
        assert(scene == kSceneSelect && entries < 2);
        return ++entries == 2;
    }
    virtual bool Disconnected() { return disconnected; }
    virtual void PollInputs() { ++polls; }
    virtual bool AdvanceFrame() {
        if (!frames) {
            return false;
        }
        --frames;
        return true;
    }
    virtual void SetDelay(int value) {
        assert(value >= 0 && value <= 8);
        delays = delays * 10 + value + 1;
    }
    virtual void SubmitSetup(MatchSetup* setup) {
        assert(setup == GetMatchSetup() && !submissions);
        ++submissions;
    }
    virtual bool SetupReady() { return ready; }
    virtual void FinishSelection() {
        assert(ready && submissions == 1 && finishes == reads);
        ++finishes;
    }
    virtual bool ReadSetup(MatchSetup* setup) {
        assert(setup == GetMatchSetup() && finishes == reads + 1);
        ++reads;
        return accepted;
    }

    int entries, polls, frames, submissions, finishes, reads, delays;
    bool ready, accepted, disconnected;
};

template<class Scene>
static void TestNetworkSelection(int mode, int selection, int loading) {
    PrepareSelection(mode);
    SelectionSession session;
    g_Network = &session;
    for (int i = 0; i < 2; ++i) {
        CInputManagerEx& input = session.inputs[i].manager;
        input.playback = true;
        input.input = 0;
        g_PlayerInputs[i] = &input;
    }
    {
        Scene scene;
        EnterSelection(scene);
        assert(session.entries == 2 && session.selected_input == session.source_input);
        assert(!scene.submitted && scene.profile_names[1] == &session.name_sprites[1]);
        session.frames = 2;
        unsigned char* keys = g_DirectInput.keyboard_state.keys;
        keys[DIK_LSHIFT] = keys[DIK_1] = keys[DIK_9] = 0x80;
        assert(scene.Update() == selection && scene.frame == 2 && session.polls == 1);
        assert(session.delays == (mode == kClientMode ? 19 : 0));
        keys[DIK_LSHIFT] = keys[DIK_1] = keys[DIK_9] = 0;

        // Confirm a stage on the first available frame. Keep the remaining
        // frame queued while the scene waits for the agreed match setup.
        scene.state = CSelect::kStages;
        scene.opacity = 0;
        session.inputs[1].manager.input = kInputFirstButton;
        session.frames = 2;
        int starts = versus_starts;
        assert(scene.Update() == selection && session.frames == 1 && scene.frame == 3);
        assert(scene.submitted && session.submissions == 1 && versus_starts == starts + 1);
        assert(session.inputs[1].manager.held.buttons[0] == 1);
        assert(scene.Update() == selection && !session.finishes && !session.reads);
        session.ready = true;
        assert(scene.Update() == selection && session.reads == 1);
        session.accepted = true;
        assert(scene.Update() == loading && session.reads == 2 && session.finishes == 2);
        assert(session.polls == 2 && scene.frame == 3 && session.frames == 1);

        SetKeyHeld(DIK_ESCAPE, 1);
        assert(scene.Update() == kSceneTitle);
        SetKeyHeld(DIK_ESCAPE, 0);
        session.disconnected = true;
        assert(scene.Update() == kSceneTitle);
        if (mode == kClientMode) {
            session.disconnected = false;
            g_GameMode = kVersusPlayerMode;
            assert(scene.Update() == kSceneTitle);
        }
        assert(session.reads == 2);
        scene.Leave(kSceneTitle);
    }
    g_PlayerInputs[0] = g_PlayerInputs[1] = NULL;
    g_Network = NULL;
}
