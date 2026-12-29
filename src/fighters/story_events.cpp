#include "fighters/story_cues.h"

#include "fighters/reimu.h"
#include "fighters/marisa.h"
#include "fighters/sakuya.h"
#include "fighters/alice.h"
#include "fighters/patchouli.h"
#include "fighters/youmu.h"
#include "fighters/remilia.h"
#include "fighters/yuyuko.h"
#include "fighters/yukari.h"
#include "fighters/suika.h"
#include "fighters/udonge.h"
#include "fighters/komachi.h"
#include "fighters/aya.h"
#include "fighters/iku.h"
#include "fighters/tenshi.h"
#include "fighters/namazu.h"

// The numeric cases are event IDs from the stage scripts. Shared cues keep
// their numbers here because a fighter may omit or replace individual steps.
bool Reimu::HandleCustomEvent(int id) {
    switch (id) {
    case 1: return story::StartPan(*this);
    case 2: return story::PanDown(*this);
    case 3: return story::FollowFighters();
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9:
        story::Launch(*this, 100, 2, 6);
        SetAction(795);
        return false;
    case 11: return story::SnapToCenter();
    case 101: return story::Appear(*this, 798, 1218, 240);
    case 102:
    case 106:
    case 111:
    case 121: return story::WaitFor(*this, kStoryIdle);
    case 103: return story::Weather(*this, kFreeGuardEscape);
    case 105: return story::FaceOpponent(*this);
    case 113:
        SetWeather(kFreeGuardEscape);
        return false;
    case 120:
        story::Launch(*this, 100, 0, 13);
        // Fall through.
    case 110:
        SetAction(796);
        return false;
    case 400:
        // A repeated entrance still shakes the camera, but creates object 951 only once.
        position.x = 800;
        position.y = 960;
        direction = -1;
        speed.y = -15;
        gravity.y = 0.5f;
        SetAction(780);
        ShakeCamera(10);
        if (!entrance_effect_spawned) {
            entrance_effect_spawned = 1;
            Spawn(951, position.x, position.y, direction, 1, 0, 0);
        }
        return false;
    case 401:
        if (action == 780 && sequence == 7) {
            return false;
        }
        return true;
    case 402:
        SetAction(780);
        SetSequence(8);
        return false;
    case 403:
        if (action == 780) {
            return true;
        }
        return false;
    case 404:
        SetAction(788);
        return false;
    case 405:
        SetAction(788);
        SetSequence(2);
        return false;
    case 406:
        if (action == 788 && sequence == 3) {
            return false;
        }
        return true;
    case 407:
        SetAction(788);
        SetSequence(4);
        return false;
    case 408:
        SetAction(780);
        SetSequence(6);
        return false;
    case 409:
        SetAction(788, 6);
        return false;
    case 410:
        SetAction(788, 7);
        return false;
    case 411:
        PlayCharacterSound(25);
        SetAction(788, 9);
        return false;
    default:
        return true;
    }
}

bool Marisa::HandleCustomEvent(int id) {
    switch (id) {
    case 1:
        story::PrepareOpening(*this);
        // Fall through to the opening camera cue.
    case 2:
    case 11: return story::SnapToCenter();
    case 3: return story::FollowFighters();
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9: return story::Enter(*this, 795);
    case 30: return story::StandReady(*this);
    case 50: return story::Enter(*this, 797);
    case 101: return story::Appear(*this, 798, 1218, 240);
    case 102:
    case 106:
    case 111:
    case 121: return story::WaitFor(*this, kStoryIdle);
    case 103: return story::Weather(*this, kShortenOnCardUse);
    case 105: return story::FaceOpponent(*this);
    case 107:
        action_data[2] = 1;
        return false;
    case 113:
        SetWeather(kShortenOnCardUse);
        return false;
    case 120:
        direction = 1;
        // Fall through.
    case 110:
        SetAction(796);
        return false;
    case 400:
        SetAction(788);
        return false;
    case 401:
        SetAction(788, 2);
        TurnKeepingSpeed();
        return false;
    case 402:
        SetAction(788, 4);
        return false;
    case 403:
        SetAction(788, 6);
        return false;
    case 404:
        SetAction(199);
        return false;
    default:
        return true;
    }
}

bool Sakuya::HandleCustomEvent(int id) {
    switch (id) {
    case 1:
        story::PrepareOpening(*this);
        // Fall through to the opening camera cue.
    case 2:
    case 11: return story::SnapToCenter();
    case 3: return story::FollowFighters();
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9: return story::Enter(*this, 795);
    case 50: return story::Enter(*this, 797);
    case 101:
        position.x = 800;
        position.y = 0;
        SetAction(798);
        return false;
    case 102:
    case 106:
    case 111:
    case 121: return story::WaitFor(*this, kStoryIdle);
    case 103: return story::Weather(*this, kCheaperCards);
    case 105: return story::FaceOpponent(*this);
    case 113:
        SetWeather(kCheaperCards);
        return false;
    case 120:
        direction = 1;
        // Fall through.
    case 110:
        SetAction(796);
        return false;
    default:
        return true;
    }
}

bool Alice::HandleCustomEvent(int id) {
    switch (id) {
    case 1: return story::EnterPan(*this);
    case 2: return story::PanDown(*this);
    case 3: return story::FollowFighters();
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9: return story::Appear(*this, 795, 70, 240);
    case 11: return story::SnapToCenter();
    case 30: return story::StandReady(*this);
    case 50: return story::Appear(*this, 797, 70, 240);
    case 101: return story::Appear(*this, 798, 1218, 240);
    case 102:
    case 106:
    case 111:
    case 121: return story::WaitFor(*this, kStoryIdle);
    case 103: return story::Weather(*this, kFastRecharge);
    case 105: return story::FaceOpponent(*this);
    case 113:
        SetWeather(kFastRecharge);
        return false;
    case 120:
        story::Launch(*this, 100, 0, 13);
        // Fall through.
    case 110:
        SetAction(796);
        return false;
    case 400:
        SetAction(788);
        return false;
    case 401:
        SetAction(788, 2);
        return false;
    case 402:
        SetAction(788, 4);
        return false;
    case 403:
        SetAction(788, 6);
        return false;
    default:
        return true;
    }
}

bool Patchouli::HandleCustomEvent(int id) {
    switch (id) {
    case 1:
        story::PrepareOpening(*this);
        // Fall through to the opening camera cue.
    case 2:
    case 11: return story::SnapToCenter();
    case 3: return story::FollowFighters();
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9:
        story::Launch(*this, 100, 2, 6);
        SetAction(797);
        return false;
    case 30: return story::StandReady(*this);
    case 50: return story::Appear(*this, 797, 480, 900);
    case 101: return story::Appear(*this, 798, 800, 900);
    case 102:
    case 106:
    case 111: return story::WaitFor(*this, kStoryIdle);
    case 103: return story::Weather(*this, kGrazeStrikes);
    case 104:
        SetWeather(kShortenOnCardUse);
        return false;
    case 105: return story::FaceOpponent(*this);
    case 110:
        SetAction(796);
        return false;
    case 113:
        SetWeather(kGrazeStrikes);
        return false;
    case 400:
        SetAction(788);
        return false;
    case 401:
        SetAction(788, 2);
        return false;
    default:
        return true;
    }
}

bool Youmu::HandleCustomEvent(int id) {
    switch (id) {
    case 1:
        story::PrepareOpening(*this);
        // Fall through to the opening camera cue.
    case 2:
    case 11: return story::SnapToCenter();
    case 3: return story::FollowFighters();
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9: return story::Enter(*this, 795);
    case 50:
        SetAction(797);
        position.x = 1218;
        position.y = 160;
        return false;
    case 101:
        position.x = 1218;
        position.y = 160;
        SetAction(798);
        return false;
    case 102:
    case 106:
    case 111:
    case 121: return story::WaitFor(*this, kStoryIdle);
    case 103: return story::Weather(*this, 3);
    case 104:
        story::Launch(*this, 100, 0, 13);
        SetAction(796);
        return false;
    case 105: return story::FaceOpponent(*this);
    case 113:
        SetWeather(3);
        return false;
    case 120:
        direction = 1;
        // Fall through.
    case 110:
        SetAction(796);
        return false;
    default:
        return true;
    }
}

bool Remilia::HandleCustomEvent(int id) {
    switch (id) {
    case 1: return story::StartPan(*this);
    case 2: return story::PanDown(*this);
    case 3: return story::FollowFighters();
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9:
        story::Launch(*this, 100, 2, 6);
        SetAction(797);
        return false;
    case 11: return story::SnapToCenter();
    case 50: return story::Appear(*this, 797, 70, 240);
    case 101: return story::Appear(*this, 798, 1218, 240);
    case 102:
    case 106:
    case 111: return story::WaitFor(*this, kStoryIdle);
    case 103: return story::Weather(*this, 6);
    case 105: return story::FaceOpponent(*this);
    case 110:
        SetAction(796);
        return false;
    case 113:
        SetWeather(6);
        return false;
    default:
        return true;
    }
}

bool Yuyuko::HandleCustomEvent(int id) {
    switch (id) {
    case 1:
        story::PrepareOpening(*this);
        // Fall through to the opening camera cue.
    case 2:
    case 11: return story::SnapToCenter();
    case 3: return story::FollowFighters();
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9: return story::Enter(*this, 795);
    case 50: return story::FloatIn(*this, 797, 480);
    case 101: return story::FloatIn(*this, 798, 800);
    case 102:
    case 106:
    case 111:
    case 121: return story::WaitFor(*this, kStoryIdle);
    case 103: return story::Weather(*this, kShortenOnCardLoss);
    case 105: return story::FaceOpponent(*this);
    case 110:
        SetAction(796);
        return false;
    case 113:
        SetWeather(kShortenOnCardLoss);
        return false;
    case 120: return story::FloatOut(*this);
    default:
        return true;
    }
}

bool Yukari::HandleCustomEvent(int id) {
    switch (id) {
    case 1: return story::EnterPan(*this);
    case 2: return story::PanDown(*this);
    case 3: return story::FollowFighters();
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9:
        story::Launch(*this, 100, 2, 6);
        SetAction(797);
        return false;
    case 11: return story::SnapToCenter();
    case 50:
        position.x = 240;
        position.y = 0;
        direction = 1;
        SetAction(797);
        return false;
    case 101:
        position.x = 960;
        position.y = 0;
        direction = -1;
        SetAction(798);
        return false;
    case 102:
    case 106:
    case 111:
    case 121:
        return story::WaitFor(*this, kStoryIdle);
    case 103:
        return story::Weather(*this, kFastRepair);
    case 104:
        SetWeather(kFreeGuardEscape);
        return false;
    case 105:
        return story::FaceOpponent(*this);
    case 110:
        SetAction(796);
        return false;
    case 113:
        SetWeather(kFastRepair);
        return false;
    case 120: return story::FloatOut(*this);
    case 155:
        SetAction(794);
        return false;
    case 156:
        // Release the wait if the sequence is reached or the action is interrupted.
        if (action == 794 && sequence == 1) {
            return false;
        }
        if (action != 794) {
            return false;
        }
        break;
    }
    return true;
}

bool Suika::HandleCustomEvent(int id) {
    switch (id) {
    case 1: return story::EnterPan(*this);
    case 2: return story::PanDown(*this);
    case 3: return story::FollowFighters();
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9:
        story::Launch(*this, 100, 2, 6);
        SetAction(797);
        return false;
    case 11: return story::SnapToCenter();
    case 50:
        position.x = 480;
        position.y = 180;
        direction = 1;
        SetAction(797);
        return false;
    case 51:
        if (action == 797 && sequence == 3) {
            return false;
        }
        return true;
    case 101: return story::Appear(*this, 798, 800, 180);
    case 102:
        if (action == 798 && sequence == 3) {
            return false;
        }
        return true;
    case 103: return story::Weather(*this, 9);
    case 105:
        // The action moves Suika to the recorded destination.
        position.y = 960;
        action_values[1] = opponent->position.x + 250 * opponent->direction;
        direction = -opponent->direction;
        SetAction(795);
        action_data[2] = 0;
        return false;
    case 106:
        if (action == 795 && sequence == 1) {
            return false;
        }
        return true;
    case 107:
        action_data[2] = 1;
        return false;
    case 110:
        SetAction(796);
        return false;
    case 111: return story::WaitFor(*this, kStoryIdle);
    case 113:
        SetWeather(9);
        return false;
    default:
        return true;
    }
}

bool Udonge::HandleCustomEvent(int id) {
    switch (id) {
    case 1:
        story::PrepareOpening(*this);
        // Fall through to the opening camera cue.
    case 2:
    case 11: return story::SnapToCenter();
    case 3: return story::FollowFighters();
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9:
        story::Launch(*this, 100, 2, 6);
        SetAction(797);
        return false;
    case 50:
        position.x = 280;
        position.y = 0;
        SetAction(797);
        return false;
    case 101:
        position.x = 1000;
        position.y = 0;
        SetAction(798);
        return false;
    case 102:
    case 106:
    case 111:
    case 121: return story::WaitFor(*this, kStoryIdle);
    case 103: return story::Weather(*this, kEndOnCardUse);
    case 104:
        SetWeather(kFreeGuardEscape);
        return false;
    case 105: return story::FaceOpponent(*this);
    case 113:
        SetWeather(kEndOnCardUse);
        return false;
    case 120:
        story::Launch(*this, 100, 0, 13);
        // Fall through.
    case 110:
        SetAction(796);
        return false;
    default:
        return true;
    }
}

bool Komachi::HandleCustomEvent(int id) {
    switch (id) {
    case 1: return story::EnterPan(*this);
    case 2: return story::PanDown(*this);
    case 3: return story::FollowFighters();
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9:
        story::Launch(*this, 100, 2, 6);
        SetAction(795);
        return false;
    case 11: return story::SnapToCenter();
    case 50: return story::Appear(*this, 797, 70, 240);
    case 101: return story::Appear(*this, 798, 1218, 240);
    case 102:
    case 106:
    case 111:
    case 121: return story::WaitFor(*this, kStoryIdle);
    case 103: return story::Weather(*this, 12);
    case 105: return story::FaceOpponent(*this);
    case 113:
        SetWeather(12);
        return false;
    case 120:
        story::Launch(*this, 100, 0, 13);
        // Fall through.
    case 110:
        SetAction(796);
        return false;
    default:
        return true;
    }
}

bool Aya::HandleCustomEvent(int id) {
    switch (id) {
    case 1: return story::EnterPan(*this);
    case 2: return story::PanDown(*this);
    case 3: return story::FollowFighters();
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9:
        story::Launch(*this, 100, 2, 6);
        SetAction(795);
        return false;
    case 11: return story::SnapToCenter();
    case 50: return story::Appear(*this, 797, 360, 600);
    case 52:
        SetAction(791);
        return false;
    case 53:
        if (action == 791 && sequence >= 2) {
            return false;
        }
        return true;
    case 101: return story::Appear(*this, 798, 920, 600);
    case 102:
    case 106:
    case 111:
    case 121: return story::WaitFor(*this, kStoryIdle);
    case 103: return story::Weather(*this, 10);
    case 105: return story::FaceOpponent(*this);
    case 113:
        SetWeather(10);
        return false;
    case 120:
        story::Launch(*this, 100, 0, 13);
        // Fall through.
    case 110:
        SetAction(796);
        return false;
    default:
        return true;
    }
}

bool Iku::HandleCustomEvent(int id) {
    float parameters[3];
    switch (id) {
    case 1: return story::EnterPan(*this);
    case 2:
        // Keep the hold counter in this switch. Moving the full descent to
        // PanDown changes VC8's register allocation throughout Iku's callback.
        story::SetPan(*this);
        action_data[0] -= 5;
        if (action_data[0] <= 0) {
            action_data[0] = 0;
            ++action_data[1];
            if (action_data[1] >= 60) {
                return false;
            }
        }
        return true;
    case 3: return story::FollowFighters();
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9:
        story::Launch(*this, 100, 2, 6);
        SetAction(797);
        return false;
    case 11: return story::SnapToCenter();
    case 50: return story::Appear(*this, 797, 70, 160);
    case 101: return story::Appear(*this, 798, 1210, 160);
    case 102:
    case 106:
    case 111: return story::WaitFor(*this, kStoryIdle);
    case 103: return story::Weather(*this, 13);
    case 105: return story::FaceOpponent(*this);
    case 110:
        SetAction(796);
        return false;
    case 113:
        SetWeather(13);
        return false;
    case 130:
        position.x = 800;
        position.y = 640;
        channels.blue = channels.green = channels.red = 32;
        action_values[1] = 100;
        action_data[0] = 0;
        SetAction(780);
        return false;
    case 131:
        action_data[0] = 1;
        return false;
    case 132:
        action_data[0] = 3;
        return false;
    case 133:
        SetWeather(kNoWeather);
        return false;
    case 134:
        SetAction(781);
        parameters[0] = 0;
        parameters[1] = 0;
        parameters[2] = 0;
        entrance_tint = 32;
        Spawn(995, 0, 0, 1, 1, parameters, 3);
        return false;
    case 135:
        SetAction(781);
        SetSequence(1);
        return false;
    case 138:
        position.x = 0;
        SetAction(kIdle);
        action_values[0] = 0;
        action_values[1] = 100;
        action_values[2] = 800;
        action_values[3] = 0;
        action_data[0] = action_data[1] = action_data[2] = action_data[3] = 0;
        action_data[4] = kStoryIdle;
        unknown_824[0] = 255;
        SetWeather(13);
        background_y = 300;
        SetBackgroundOffset(0, background_y);
        return false;
    case 139:
        position.x = kStageWidth;
        SetAction(kStoryIdle);
        action_values[0] = 0;
        action_values[1] = 100;
        action_values[2] = 800;
        action_data[0] = action_data[1] = action_data[2] = action_data[3] = 0;
        action_data[4] = kStoryIdle;
        unknown_824[0] = 255;
        SetWeather(13);
        background_y = 300;
        SetBackgroundOffset(0, background_y);
        return false;
    default:
        return true;
    }
}

bool Tenshi::HandleCustomEvent(int id) {
    switch (id) {
    case 1: return story::EnterPan(*this);
    case 2: return story::PanDown(*this);
    case 3: return story::FollowFighters();
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9:
        story::Launch(*this, 100, 2, 6);
        SetAction(797);
        return false;
    case 11: return story::SnapToCenter();
    case 50: return story::Appear(*this, 797, 480, 960);
    case 101: return story::Appear(*this, 798, 800, 960);
    case 102:
    case 106:
    case 111:
    case 136:
    case 138: return story::WaitFor(*this, kStoryIdle);
    case 103: return story::Weather(*this, kRandomWeather);
    case 105: return story::FaceOpponent(*this);
    case 110:
        SetAction(796);
        return false;
    case 113:
        SetWeather(kRandomWeather);
        return false;
    // This shorter pan advances one unit and snaps on every tick.
    case 130: return story::StartPan(*this, 180);
    case 131:
        g_Camera.OverrideX(true, 640);
        OverrideCameraY(true, action_data[0]);
        g_Camera.Snap();
        if (--action_data[0] > 0) {
            return true;
        }
        return false;
    case 132:
        SetAction(788);
        return false;
    case 133:
        ShakeCamera(6);
        return false;
    case 134:
        SetAction(780);
        position.x = 800;
        position.y = 100;
        g_Camera.OverrideX(true, 640);
        g_Camera.OverrideY(true, 0);
        ShakeCamera(25);
        return false;
    case 135:
        SetAction(781);
        return false;
    case 137:
        SetAction(782);
        return false;
    case 139:
        unknown_86c[1] = 1;
        return false;
    default:
        return true;
    }
}

bool Namazu::HandleCustomEvent(int id) {
    switch (id) {
    case 1:
        story::PrepareOpening(*this);
        // Fall through to the opening camera cue.
    case 2:
    case 11: return story::SnapToCenter();
    case 3: return story::FollowFighters();
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9: return story::Enter(*this, 795);
    case 50: return story::FloatIn(*this, 797, 480);
    case 101: return story::FloatIn(*this, 798, 800);
    case 102:
    case 106:
    case 111:
    case 121: return story::WaitFor(*this, kStoryIdle);
    case 103: return story::Weather(*this, kShortenOnCardLoss);
    case 105: return story::FaceOpponent(*this);
    case 110:
        SetAction(796);
        return false;
    case 113:
        SetWeather(kShortenOnCardLoss);
        return false;
    case 120: return story::FloatOut(*this);
    case 400:
        PlayCharacterSound(2);
        position.x = 800;
        position.y = 960;
        SetAction(780);
        speed.y = -15;
        return false;
    case 401: return story::WaitFor(*this, kStoryIdle);
    default:
        return true;
    }
}
