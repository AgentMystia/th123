#include "fighters/story_cues.h"

#include "battle/screen_fade.h"
#include "fighters/chirno.h"
#include "fighters/meirin.h"
#include "fighters/sanae.h"
#include "fighters/suwako.h"
#include "fighters/utsuho.h"

#include <cmath>

namespace {

// The single-argument SetAction initializes the default sequence first.
// SetAction(action, sequence) would instead run InitializeAction on that sequence.
__forceinline bool BeginSequence(Character& actor, short action, short sequence) {
    actor.SetAction(action);
    actor.SetSequence(sequence);
    return false;
}

__forceinline bool WaitForSequence(const Character& actor, short action, short sequence) {
    if (actor.action == action && actor.sequence == sequence) {
        return false;
    }
    return true;
}

__forceinline bool StandAt(Character& actor, float x) {
    actor.position.x = x;
    actor.position.y = 0;
    actor.Stop();
    actor.SetAction(Character::kIdle);
    return false;
}

} // namespace

bool Chirno::HandleCustomEvent(int id) {
    switch (id) {
    case 1:
        story::PrepareOpening(*this);
        // Fall through to the opening camera cue.
    case 2:
    case 11: return story::SnapToCenter();
    case 3:
        story::CenterCamera(false);
        clamp_horizontal = true;
        return false;
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9: return story::Enter(*this, 795);
    case 20: return StandAt(*this, 100);
    case 50:
        SetAction(797);
        position.x = 0;
        position.y = 240;
        Stop();
        speed.x = 13;
        speed.y = 0;
        gravity.y = 0.5f;
        return false;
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
    case 300:
        position.x = 480;
        direction = 1;
        SetAction(780);
        return false;
    case 301:
        speed.x = 0;
        SetAction(kStoryIdle);
        position.x = 480;
        direction = -1;
        return false;
    case 302:
        SetAction(788);
        SetSequence(1);
        direction = 1;
        return false;
    case 303:
        SetAction(788, 9);
        return false;
    case 304:
        SetAction(791);
        return false;
    case 305:
        SetAction(788, 11);
        return false;
    case 306:
        FadeOut(0xff000000, 60);
        return false;
    case 307:
        // Each tick adds the current velocity before slowing the pan.
        action_values[0] = 4;
        action_values[1] = 0;
        return false;
    case 308:
        g_Camera.OverrideX(true, 640);
        action_values[1] += action_values[0];
        action_values[0] -= 0.05f;
        OverrideCameraY(true, action_values[1]);
        g_Camera.OverrideScale(true, 1);
        if (action_values[0] <= 0) {
            return false;
        }
        return true;
    case 309:
        SetAction(788, 13);
        return false;
    case 310:
        SetAction(788, 15);
        position.x = 480;
        direction = 1;
        position.y = 960;
        speed.y = -15;
        gravity.y = 0.5f;
        return false;
    case 311: return WaitForSequence(*this, 788, 6);
    case 312:
        SetAction(788, 22);
        return false;
    case 313:
        if (action == 788) {
            return true;
        }
        return false;
    case 314:
        SetAction(788, 26);
        return false;
    case 315:
        SetAction(788, 28);
        return false;
    case 400:
        position.x = 800;
        direction = -1;
        SetAction(780);
        return false;
    case 401:
        speed.x = 0;
        SetAction(kStoryIdle);
        position.x = 800;
        direction = 1;
        return false;
    case 402: return BeginSequence(*this, 788, 7);
    case 403: return BeginSequence(*this, 788, 1);
    case 404: return BeginSequence(*this, 788, 3);
    case 405:
        SetAction(788);
        SetSequence(1);
        direction = -1;
        return false;
    case 406: return BeginSequence(*this, 788, 5);
    case 407: return BeginSequence(*this, 788, 6);
    default:
        return true;
    }
}

bool Meirin::HandleCustomEvent(int id) {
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
    case 20: return StandAt(*this, 480);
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
    case 300:
        SetAction(788, 9);
        return false;
    case 301:
        SetAction(788, 11);
        direction = 1;
        action_data[0] = 30;
        return false;
    case 302:
    case 304:
    case 409: return WaitForSequence(*this, 788, 2);
    case 303:
        SetAction(788, 12);
        direction = -1;
        action_data[0] = 480;
        return false;
    case 305:
        direction = 1;
        // Fall through.
    case 406: return BeginSequence(*this, 788, 5);
    case 306: return BeginSequence(*this, 788, 13);
    case 307: return BeginSequence(*this, 788, 15);
    case 400:
        SetAction(kStoryIdle);
        position.x = 800;
        return false;
    case 401:
        SetAction(788);
        SetSequence(0);
        direction = 1;
        return false;
    case 402: return BeginSequence(*this, 788, 1);
    case 403: return BeginSequence(*this, 788, 3);
    case 404:
        if (action == kStoryIdle) {
            direction = -1;
            return false;
        }
        return true;
    case 405: return BeginSequence(*this, 788, 4);
    case 407: return WaitForSequence(*this, 788, 6);
    case 408:
        SetAction(788, 8);
        direction = -1;
        action_data[0] = 30;
        return false;
    case 410:
        SetAction(788, 7);
        direction = 1;
        action_data[0] = 800;
        return false;
    case 411: return WaitForSequence(*this, 788, 2);
    default:
        return true;
    }
}

bool Sanae::HandleCustomEvent(int id) {
    float summon[3];
    float cue[3];
    float pair[3];
    switch (id) {
    case 1:
        story::PrepareOpening(*this);
        // Fall through to the opening camera cue.
    case 2:
    case 11: return story::SnapToCenter();
    case 3:
        story::CenterCamera(false);
        clamp_horizontal = true;
        return false;
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51:
    case 53:
    case 102: return story::WaitFor(*this, kIdle);
    case 8:
        SetAction(139);
        cue[0] = 0;
        cue[1] = 0;
        cue[2] = 0;
        Spawn(999, position.x, position.y, 1, 1, cue, 3);
        return false;
    case 9: return story::Enter(*this, 795);
    case 20: return StandAt(*this, 480);
    case 50:
        SetAction(797);
        position.x = 0;
        position.y = 240;
        Stop();
        speed.x = 13;
        speed.y = 0;
        gravity.y = 0.5f;
        return false;
    case 52:
        SetAction(kFalling);
        position.y = 800;
        gravity.y = 0.5f;
        position.x = 480;
        speed.x = 0;
        speed.y = 0;
        return false;
    case 101:
        position.x = 1218;
        position.y = 240;
        SetAction(798);
        Stop();
        speed.x = 13;
        speed.y = 0;
        gravity.y = 0.5f;
        return false;
    case 103: return story::Weather(*this, kShortenOnCardUse);
    case 105: return story::FaceOpponent(*this);
    case 106:
    case 111:
    case 121: return story::WaitFor(*this, kStoryIdle);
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
    case 300: return BeginSequence(*this, 788, 0);
    case 301:
        TurnKeepingSpeed();
        return BeginSequence(*this, 788, 1);
    case 302: return WaitForSequence(*this, 788, 2);
    case 303: return BeginSequence(*this, 788, 3);
    case 304:
        SetAction(791);
        return false;
    case 305: return BeginSequence(*this, 788, 4);
    case 306:
        SetWeather(6);
        return false;
    case 307: return BeginSequence(*this, 788, 6);
    case 308: return WaitForSequence(*this, 788, 7);
    case 309: return BeginSequence(*this, 788, 8);
    case 310: return WaitForSequence(*this, 788, 9);
    case 311: return BeginSequence(*this, 788, 10);
    case 312: return BeginSequence(*this, 788, 12);
    case 313:
        SetAction(780);
        return false;
    case 314:
        if (action == 780) {
            return true;
        }
        return false;
    case 315:
        summon[0] = 0;
        summon[1] = 0;
        summon[2] = 1;
        Spawn(990, 640, 960, direction, 2, summon, 3);
        unknown_8ae = true;
        return false;
    case 316:
        unknown_8ae = false;
        return false;
    case 317: return BeginSequence(*this, 788, 10);
    case 318: return BeginSequence(*this, 788, 16);
    case 319:
        position.x = 200;
        // Fall through.
    case 336:
        direction = 1;
        return BeginSequence(*this, 780, 5);
    case 320:
        if (position.x > 850) {
            SetAction(kStoryIdle);
            speed.x = 0;
            return false;
        }
        return true;
    case 321:
        direction = -1;
        return BeginSequence(*this, 780, 5);
    case 322:
        if (position.x < 560) {
            SetAction(kStoryIdle);
            speed.x = 0;
            return false;
        }
        return true;
    case 323:
        direction = 1;
        return BeginSequence(*this, 788, 18);
    case 324:
        ShakeCamera(6);
        PlayCharacterSound(200);
        return false;
    case 325:
        ShakeCamera(10);
        PlayCharacterSound(200);
        return false;
    case 326: return BeginSequence(*this, 788, 20);
    case 327: return BeginSequence(*this, 788, 22);
    case 328:
        action_values[0] = 800;
        return false;
    case 329:
        g_Camera.OverrideX(true, 640);
        g_Camera.OverrideY(true, 900);
        g_Camera.OverrideScale(true, 1);
        action_values[0] *= 0.9f;
        if (action_values[0] <= 10) {
            return false;
        }
        return true;
    case 330:
        // Start the pair just once. Later calls wait for two separate signals.
        if (!unknown_86c[0]) {
            PlayCharacterSound(201);
            pair[0] = 0;
            pair[1] = 0;
            pair[2] = 0;
            unknown_86c[0] = 1;
            Spawn(981, 640, 3000, direction, 1, pair, 3);
            pair[2] = 1;
            Spawn(981, 640, 1000, direction, 1, pair, 3);
        }
        if (unknown_86c[1]) {
            g_Camera.OverrideY(true, 0);
            if ((g_BattleFrame & 3) == 0) {
                ShakeCamera(5);
            }
        }
        if (unknown_86c[2]) {
            ShakeCamera(20);
            PlayCharacterSound(202);
            return false;
        }
        return true;
    case 331:
        ShakeCamera(20);
        return false;
    case 332:
        FadeOut(0xffffffff, 6);
        return false;
    case 333: return BeginSequence(*this, 788, 24);
    case 334: return BeginSequence(*this, 788, 27);
    case 335: return BeginSequence(*this, 788, 29);
    case 337:
        if (std::fabs(opponent->position.x - position.x) <= 150) {
            SetAction(kStoryIdle);
            speed.x = 0;
            return false;
        }
        return true;
    case 338:
        direction = -1;
        return BeginSequence(*this, 780, 6);
    default:
        return true;
    }
}

bool Suwako::HandleCustomEvent(int id) {
    switch (id) {
    case 1:
        story::PrepareOpening(*this);
        // Fall through to the opening camera cue.
    case 2:
    case 11: return story::SnapToCenter();
    case 3:
        story::CenterCamera(false);
        clamp_horizontal = true;
        return false;
    case 4: return story::HoldCenter();
    case 5: return story::Stand(*this);
    case 6: return story::Drop(*this);
    case 7:
    case 51: return story::WaitFor(*this, kIdle);
    case 8: return story::SpawnCue(*this);
    case 9: return story::Enter(*this, 795);
    case 50: return story::Enter(*this, 797);
    case 101: return story::Appear(*this, 780, 640, 600);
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
        position.x = 560;
        position.y = 1000;
        direction = -1;
        return BeginSequence(*this, 780, 1);
    case 401:
        direction = -1;
        return BeginSequence(*this, 780, 3);
    case 402:
        SetAction(788);
        return false;
    case 403: return BeginSequence(*this, 788, 2);
    case 404: return BeginSequence(*this, 788, 4);
    case 405: return BeginSequence(*this, 780, 4);
    case 406: return BeginSequence(*this, 780, 8);
    case 407:
        direction = -1;
        return BeginSequence(*this, 780, 11);
    case 408: return BeginSequence(*this, 788, 6);
    case 409: return WaitForSequence(*this, 788, 7);
    case 410:
        direction = -1;
        return BeginSequence(*this, 780, 16);
    case 499:
        SetBackgroundOffset(0, 0);
        return false;
    default:
        return true;
    }
}

bool Utsuho::HandleCustomEvent(int id) {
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
    case 130: return story::StartPan(*this, 360);
    case 131:
        g_Camera.OverrideX(true, 640);
        OverrideCameraY(true, action_data[0]);
        g_Camera.Snap();
        if (--action_data[0] > 0) {
            return true;
        }
        return false;
    case 400:
        SetAction(780);
        position.x = 1000;
        direction = -1;
        position.y = 400;
        gravity.y = 0.5f;
        speed.x = 8;
        return false;
    case 401:
        if (action == 780) {
            return true;
        }
        return false;
    case 402:
        SetAction(788);
        return false;
    case 403: return BeginSequence(*this, 788, 1);
    case 404: return BeginSequence(*this, 788, 3);
    case 405: return BeginSequence(*this, 788, 5);
    case 406: return WaitForSequence(*this, 788, 6);
    case 407: return BeginSequence(*this, 99, 2);
    case 408:
        position.x = 800;
        position.y = 560;
        SetAction(780, 2);
        speed.x = 0;
        direction = -1;
        action_data[0] = 0;
        speed.y = -6;
        gravity.y = 0;
        return false;
    case 409:
        g_Camera.OverrideX(true, 640);
        OverrideCameraY(true, position.y);
        g_Camera.OverrideScale(true, 1);
        return false;
    case 410:
        gravity.y = 0;
        SetAction(780, 5);
        direction = -1;
        return false;
    case 411:
        clamp_horizontal = false;
        Stop();
        SetAction(791);
        return false;
    case 312: return story::HoldCenter();
    default:
        return true;
    }
}
