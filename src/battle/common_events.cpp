#include "battle/character.h"

#include "background/manager.h"
#include "battle/screen_fade.h"
#include "core/sound.h"

namespace {

// All three stage cues reset the offset, including when the stage has already changed.
__forceinline void SwitchStage(CharacterEx& scene, int stage) {
    scene.SetBackgroundOffset(0, 0);
    if (g_StageId == 6) {
        scene.ChangeStage(stage, 0);
        PlayStageTrack("data/bgm/st05.ogg");
    }
}

__forceinline void ResumeMovement(CharacterEx& fighter) {
    fighter.clamp_horizontal = true;
    fighter.clamp_vertical = true;
    fighter.flag_868 = false;
    fighter.counters[5] = 0;
    fighter.counters[4] = 0;
    fighter.counters[3] = 0;
    fighter.counters[1] = 0;
    fighter.counters[2] = 0;
    fighter.counters[0] = 0;
}

} // namespace

// Return true while the script must wait. Unrecognized cues belong to the fighter.
bool CharacterEx::HandleEvent(int id) {
    switch (id) {
    case 100:
        position.x = kStageWidth;
        SetAction(kStoryIdle);
        return false;
    case 150:
        g_Camera.OverrideX(true, 640);
        OverrideCameraY(true, action_data[0]);
        g_Camera.OverrideScale(true, 1);
        SetAction(799);
        return false;
    case 151:
        SetAction(790);
        return false;
    case 152:
        return_to_idle = 1;
        return false;
    case 153:
        SetWeather(kNoWeather);
        return false;
    case 154:
        skip_wakeup = true;
        return false;

    // The two long white fades have different durations from the black pair.
    case 160:
        FadeOut(0xff000000, 60);
        return false;
    case 161:
        FadeIn(0xff000000, 60);
        return false;
    case 162:
        FadeOut(0xffffffff, 60);
        return false;
    case 163:
        FadeIn(0xffffffff, 180);
        return false;
    case 164:
        FadeOut(0xff000000, 15);
        return false;
    case 165:
        FadeIn(0xff000000, 15);
        return false;
    case 166:
        FadeOut(0xffffffff, 15);
        return false;
    case 167:
        FadeIn(0xffffffff, 15);
        return false;
    case 168:
        FadeOut(0xffffffff, 180);
        return false;

    case 170:
        spawn_effect = true;
        effect_delay = 0;
        effect_time = 120;
        return false;
    case 171:
        spawn_effect = false;
        return false;

    case 180:
        SwitchStage(*this, 5);
        return false;
    case 181:
        SwitchStage(*this, 10);
        return false;
    case 182:
        SwitchStage(*this, 0);
        return false;

    case 200:
        if (action == kLastDown && sequence == 2) {
            return false;
        }
        return true;
    case 201:
        SetAction(kLastDown);
        SetSequence(3);
        return false;
    case 202:
        if (action == kIdle || action == kStoryIdle) {
            return false;
        }
        return true;
    case 203:
        SetAction(kIdle);
        ResumeMovement(*this);
        return false;
    case 204:
        position.x = 480;
        position.y = GroundHeight();
        Stop();
        SetAction(kIdle);
        direction = 1;
        return false;
    case 205:
        position.x = 800;
        position.y = GroundHeight();
        Stop();
        SetAction(kLastDown);
        SetSequence(2);
        direction = -1;
        return false;
    case 206:
        SetAction(kStoryIdle);
        ResumeMovement(*this);
        return false;
    case 210:
        knocked_out = false;
        flag_868 = false;
        round_ready = true;
        return false;
    default:
        return HandleCustomEvent(id);
    }
}
