#include "game/scenario.h"
#include "game/character_manager.h"
#include "game/poll_interval.h"
#include "game/scenario_commands.h"
#include "game/mode.h"
#include "battle/character.h"
#include "core/sound.h"
#include "input/input_manager.h"
#include "replay/frame_input.h"
#include "sound/track.h"

#include <mbstring.h>

static __forceinline void ConsumeFrame(Replay* replay, unsigned short* out) {
    SectionGuard guard(replay->lock);
    ReplayInput::Pop(*replay->current, out);
}

// The low word of the battle clock is the marker for a scenario transition.
static __forceinline bool OnReplayFrame() {
    unsigned short value;
    if (static_cast<unsigned short>(g_BattleFrame) != ReplayInput::Peek(CurrentReplay(), &value))
        return false;
    ConsumeFrame(CurrentReplay(), &value);
    return true;
}

static __forceinline Character* ResolveActor(CScenarioData::Portraits::iterator portrait) {
    return g_CharacterManager->Get(portrait->second.side);
}

static __forceinline void RecordFrame() {
    if (ReplayMode() == kReplayRecord) {
        const unsigned short frame = static_cast<unsigned short>(g_BattleFrame);
        CurrentReplay()->PushInput(frame);
    }
}

static __forceinline bool TryActivate(CScenarioData::Portraits::iterator portrait) {
    if (!g_CharacterManager->IsActive(portrait->second.side)) {
        if (!g_CharacterManager->Activate(portrait->second.side))
            return false;
        Character* actor = ResolveActor(portrait);
        actor->ResetRound();
        actor->ReplaceOpponent(g_CharacterManager->Get(0));
    }
    return true;
}

signed char CScenarioData::Update() {
    using namespace ScenarioCommands;
    Portraits::iterator portrait;

    signal = 0;
    effects.ForEach(&SystemEffectObjectBase::Update);
    AdvanceImages(backgrounds);
    AdvanceImages(overlays);
    for (portrait = portraits.begin(); portrait != portraits.end(); ++portrait)
        portrait->second.Update();
    window.Update();

    if (show_window) {
        if (window_height < 40)
            window_height += 4;
        else
            AdvanceImages(text_layers);
    } else if (text_layers.empty()) {
        if (window_height > 0)
            window_height -= 4;
    } else {
        for (Images::iterator image = text_layers.begin(); image != text_layers.end(); ++image)
            image->fade_step = -20;
        AdvanceImages(text_layers);
    }

    // Only one actor can block a frame. Playback must wait for a guest load
    // at its recorded frame, while live play can yield to the next update.
    for (portrait = portraits.begin(); portrait != portraits.end(); ++portrait) {
        if (!portrait->second.waiting_for_action)
            continue;
        if (ReplayMode() == kReplayPlayback) {
            if (!OnReplayFrame())
                return 1;
            if (!g_CharacterManager->IsActive(portrait->second.side)) {
                PollInterval interval(16);
                while (!g_CharacterManager->Activate(portrait->second.side))
                    interval.Wait();
                Character* actor = ResolveActor(portrait);
                actor->ResetRound();
                actor->ReplaceOpponent(g_CharacterManager->Get(0));
            }
        } else if (!TryActivate(portrait)) {
            return 1;
        }
        RecordFrame();
        Character* actor = ResolveActor(portrait);
        portrait->second.waiting_for_action = actor->HandleEvent(portrait->second.action);
        if (!portrait->second.waiting_for_action)
            paused = false;
        return 1;
    }

    // The panel owns the input for its entire animation, including fade-out.
    if (results.Update()) {
        if (ReplayMode() == kReplayPlayback) {
            // Use the word written by Peek here. Reading its return value as
            // on the guest path changes VC8's deque bounds check.
            unsigned short marker;
            ReplayInput::Peek(CurrentReplay(), &marker);
            if (static_cast<unsigned short>(g_BattleFrame) == marker) {
                ConsumeFrame(CurrentReplay(), &marker);
                results.Dismiss();
            }
        } else if (input->held.buttons[0] == 1 || input->held.buttons[2]) {
            RecordFrame();
            results.Dismiss();
        }
        return 1;
    }
    if (delay) {
        --delay;
        return 1;
    }
    if (ending) {
        for (portrait = portraits.begin(); portrait != portraits.end(); ++portrait) {
            if (portrait->second.visible)
                return -1;
        }
        ResetState();
        return 0;
    }
    // Automatic advance resumes on the frame when the timer expires.
    // A manual timed pause consumes that frame before continuing.
    if (auto_advance) {
        if (pause_frames && !--pause_frames)
            paused = false;
    } else if (paused) {
        if (pause_frames) {
            if (!--pause_frames)
                paused = false;
            return 1;
        }
        if (ReplayMode() == kReplayPlayback) {
            unsigned short frame;
            if (static_cast<unsigned short>(g_BattleFrame) != CurrentReplay()->PeekInput(&frame))
                return 1;
            // This call site uses the public methods. VC8 emits the lock pair
            // without an exception cleanup around ReplayRound::PopInput.
            Replay* replay = CurrentReplay();
            replay->lock.Enter();
            ReplayRound* round = replay->current;
            round->PopInput(&frame);
            replay->lock.Leave();
        } else {
            if (input->held.buttons[0] != 1 && !input->held.buttons[2])
                return 1;
            RecordFrame();
        }
        pause_frames = 0;
        paused = false;
    }

    // Run commands in order until one yields to the next game frame.
    while (!paused) {
        CCommandBase* command = script.Next();
        if (!command)
            return 0;
        switch (command->id) {
        case kText: {
            Text* line = static_cast<Text*>(command);
            if (new_page) {
                text = text_color;
                for (portrait = portraits.begin(); portrait != portraits.end(); ++portrait)
                    portrait->second.speaking = false;
                FadeText();
                new_page = false;
            }
            portrait = portraits.find(speaker);
            if (portrait != portraits.end())
                portrait->second.speaking = true;
            show_window = true;
            text += line->arg1;

            // Only a trailing marker controls a pause. A Shift-JIS trail byte
            // equal to one of these characters is still part of the glyph.
            const unsigned char* wait = _mbsrchr(
                reinterpret_cast<const unsigned char*>(line->arg1.c_str()), '@');
            const unsigned char* page = _mbsrchr(
                reinterpret_cast<const unsigned char*>(line->arg1.c_str()), '\\');
            bool wait_here = false;
            bool turn_page = false;
            if (wait)
                wait_here = reinterpret_cast<const char*>(wait) - line->arg1.c_str() + 1
                            == line->arg1.size();
            if (page)
                turn_page = reinterpret_cast<const char*>(page) - line->arg1.c_str() + 1
                            == line->arg1.size();
            if (wait_here) {
                text.erase(text.end() - 1, text.end());
                SetText(text);
                text += "<br>";
                paused = true;
            } else if (turn_page) {
                text.erase(text.end() - 1, text.end());
                SetText(text);
                new_page = true;
                paused = true;
            } else {
                text += "<br>";
            }
            break;
        }
        case kCharacter: {
            CComCharacter* actor = static_cast<CComCharacter*>(command);
            AddCharacter(actor->name, actor->name, actor->side, actor->x, actor->y,
                         actor->red, actor->green, actor->blue);
            break;
        }
        case kFace: {
            Face* face = static_cast<Face*>(command);
            Portraits::iterator it = portraits.find(face->arg1);
            if (it == portraits.end())
                break;
            ScenarioPortrait& actor = it->second;
            std::string path;
            unsigned width, height;
            if (!face->arg2.empty()) {
                path = "data/character/" + actor.name + "/stand/" + face->arg2 + ".bmp";
                g_TextureManager.Release(actor.texture);
                actor.texture = g_TextureManager.Load(path.c_str(), &width, &height);
                actor.sprite.SetTexture(actor.texture, 0, 0, width, height, width / 2, height);
                actor.sprite.SetScale(actor.direction, 1);
                actor.showing = true;
            } else {
                actor.showing = false;
            }
            SetTextColor(actor.red, actor.green, actor.blue);
            speaker = it->first;
            speaker_slot = it->second.side;
            break;
        }
        case kBalloon: {
            PositionedObject* balloon = static_cast<PositionedObject*>(command);
            Portraits::iterator it = portraits.find(balloon->arg1);
            if (it == portraits.end()) {
                balloon_tail = 0;
                window.Reset();
            } else {
                speaker = balloon->arg1;
                balloon_tail = balloon->arg2;
                balloon_x = balloon->arg3;
                balloon_y = balloon->arg4;
                SetTextColor(it->second.red, it->second.green, it->second.blue);
                speaker_slot = it->second.side;
            }
            break;
        }
        case kAction: {
            NamedAction* action = static_cast<NamedAction*>(command);
            Portraits::iterator it = portraits.find(action->arg1);
            if (it == portraits.end())
                break;
            it->second.waiting_for_action = true;
            it->second.action = action->arg2;
            paused = true;
            if (it->second.side != 0 && it->second.side != 1)
                return 1;
            Character* actor = g_CharacterManager->Get(it->second.side);
            it->second.waiting_for_action = actor->HandleEvent(it->second.action);
            if (it->second.waiting_for_action)
                return 1;
            paused = false;
            break;
        }
        case kObject: {
            PositionedObject* object = static_cast<PositionedObject*>(command);
            effects.Create(object->arg1.c_str(), static_cast<short>(object->arg2),
                           object->arg3, object->arg4);
            break;
        }
        case kStage: {
            Pair* stage = static_cast<Pair*>(command);
            ChangeStage(stage->arg1, stage->arg2);
            break;
        }
        case kPlayBgm:
            PlayStageTrack(static_cast<Text*>(command)->arg1.c_str());
            break;
        case kStopBgm:
            StopStageTrack();
            break;
        case kFadeBgm: {
            Pair* fade = static_cast<Pair*>(command);
            FadeStageTrack(fade->arg1, fade->arg2);
            break;
        }
        case kCrossFadeBgm: {
            CrossFade* fade = static_cast<CrossFade*>(command);
            CrossfadeStageTrack(fade->arg1.c_str(), fade->arg2, fade->arg3);
            break;
        }
        case kPlaySE: {
            NamedAction* sound = static_cast<NamedAction*>(command);
            Portraits::iterator it = portraits.find(sound->arg1);
            if (it == portraits.end())
                PlaySystemSound(sound->arg2);
            else {
                Character* actor = g_CharacterManager->Get(it->second.side);
                actor->PlayCharacterSound(sound->arg2);
            }
            break;
        }
        case kBackground: {
            Text* background = static_cast<Text*>(command);
            for (Images::iterator image = backgrounds.begin(); image != backgrounds.end(); ++image)
                image->fade_step = -5;
            if (!background->arg1.empty()) {
                backgrounds.push_back(ScenarioImage());
                unsigned width, height;
                backgrounds.back().texture = g_TextureManager.Load(
                    background->arg1.c_str(), &width, &height);
                backgrounds.back().sprite.SetTexture(backgrounds.back().texture, 0, 0, width, height);
                backgrounds.back().sprite.SetColor(0xffffff);
            }
            break;
        }
        case kCG: {
            NamedValues* overlay = static_cast<NamedValues*>(command);
            int step = 5;
            if (overlay->arg4) {
                step = 255 / overlay->arg4;
                if (step <= 1)
                    step = 1;
            }
            for (Images::iterator image = overlays.begin(); image != overlays.end(); ++image)
                image->fade_step = static_cast<signed char>(-step);
            overlays.push_back(ScenarioImage());
            if (overlay->arg1 == "BLACK") {
                overlays.back().texture = 0;
                overlays.back().sprite.SetTexture(0, 0, 0, 640, 480);
                overlays.back().sprite.SetColor(0);
                overlays.back().fade_step = static_cast<signed char>(step);
                text_fade_step = step;
            } else if (!overlay->arg1.empty()) {
                unsigned width, height;
                overlays.back().texture = g_TextureManager.Load(overlay->arg1.c_str(), &width, &height);
                overlays.back().sprite.SetTexture(overlays.back().texture, 0, 0, width, height,
                                                  -overlay->arg2, -overlay->arg3);
                overlays.back().sprite.SetColor(0xffffff);
                overlays.back().fade_step = static_cast<signed char>(step);
            }
            break;
        }
        case kNext:
            pause_frames = static_cast<Number*>(command)->arg1;
            auto_advance = true;
            break;
        case kLabel:
            if (!static_cast<Text*>(command)->arg1.compare("Start"))
                return 1;
            break;
        case kFont: {
            NamedValues* font_command = static_cast<NamedValues*>(command);
            strcpy_s(style.face, sizeof(style.face), font_command->arg1.c_str());
            style.height = font_command->arg2;
            FontStyle& output = style;
            int margin = font_command->arg3;
            output.margin_x = 0;
            output.margin_y = margin;
            int spacing = font_command->arg4;
            output.spacing = 0;
            output.line_spacing = spacing;
            font.SetStyle(output);
            break;
        }
        case kTextColor: {
            Text* color = static_cast<Text*>(command);
            if (!text_color.empty())
                text += "</color>";
            if (color->arg1 == "End") {
                text_color = "";
            } else {
                text_color = "<color ";
                text_color += color->arg1;
                text_color += ">";
                text += text_color;
            }
            break;
        }
        case kWindowColor: {
            WindowColor* color = static_cast<WindowColor*>(command);
            if (color->arg1)
                window_color = (color->arg1 << 24) | (color->arg2 << 16) |
                               (color->arg3 << 8) | color->arg4;
            else
                window_color = 0;
            break;
        }
        case kWindowPos: {
            Pair* position = static_cast<Pair*>(command);
            text_x = static_cast<float>(position->arg1);
            text_y = static_cast<float>(position->arg2);
            break;
        }
        case kHide:
            if (static_cast<Number*>(command)->arg1) {
                for (portrait = portraits.begin(); portrait != portraits.end(); ++portrait)
                    portrait->second.showing = false;
                show_window = false;
            } else {
                for (portrait = portraits.begin(); portrait != portraits.end(); ++portrait)
                    portrait->second.showing = true;
            }
            break;
        case kSleep:
            delay = static_cast<Number*>(command)->arg1;
            return 1;
        case kResult:
            results.Show();
            return 1;
        case kStaffRoll:
            FadeOutStageTrack(5000, 1000);
            signal = 1;
            auto_advance = true;
            return 1;
        case kEnd:
            for (portrait = portraits.begin(); portrait != portraits.end(); ++portrait)
                portrait->second.showing = false;
            show_window = false;
            ending = true;
            g_CharacterManager->Release(3);
            return -1;
        }
    }
    return 1;
}
