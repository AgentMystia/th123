#include "battle/battle_manager.h"
#include "battle/character.h"
#include "battle/hud.h"
#include "core/sound.h"
#include "game/match.h"
#include "game/mode.h"
#include "game/story_manager.h"
#include "input/menu_battle.h"
#include "input/progress.h"
#include "replay/replay.h"

void CBattleManagerStory::Reset() {
    if (g_StoryManager)
        g_StoryManager->scenario.Reset();
}

void CBattleManagerStory::Draw() {
    CBattleManagerBase::Draw();
    if (phase == kIntro || phase == kResults || phase == kExit || phase == kDialogue)
        g_StoryManager->Draw();
}

void CBattleManagerStory::AdvanceFrame() {
    g_WeatherTimer = 0;
    CBattleManagerBase::AdvanceFrame();
}

void CBattleManagerStory::KnockOut(Character* player) {
    player->knocked_out = kStoryKnockout;
    if (player->control_mode == Character::kStoryOpponent) {
        if (player->cards > 1) {
            CreateContactEffect(64, player->direction);
        } else {
            GetGameProgress()->QueueRandomReward();
            CreateContactEffect(66, player->direction);
        }
    } else {
        CreateContactEffect(67, player->direction);
    }
}

int CBattleManagerStory::UpdateIntro() {
    ClearInputs();
    if (!g_StoryManager->Update())
        SetPhase(kRoundStart);
    UpdateCharacters();
    AdvanceCharacters();
    FinishFrame();
    return 0;
}

int CBattleManagerStory::UpdateRoundStart() {
    if (info->slide_time)
        --info->slide_time;
    UpdateInputs();
    ClearAttackInputs();
    UpdateCharacters();
    ResolvePush();
    AdvanceCharacters();
    FinishFrame();
    if (fight_ready)
        SetPhase(kFight);
    return 0;
}

int CBattleManagerStory::UpdateFight() {
    if (info->slide_time)
        --info->slide_time;
    UpdateInputs();
    UpdateCharacters();
    ResolveAttacks();
    ResolvePush();
    AdvanceCharacters();
    FinishFrame();
    ScoreRound();
    return 0;
}

int CBattleManagerStory::UpdateRoundEnd() {
    unsigned duration = 0;
    switch (transition) {
    case 0: case 3: duration = 0; break;
    case 1: case 4: duration = 120; break;
    case 2: case 5: duration = 180; break;
    }
    if (phase_frame >= duration || !(phase_frame & 3)) {
        UpdateInputs();
        if (transition == 2 && phase_frame > duration)
            ClearInputs();
        unsigned char knocked_out = players[0]->knocked_out;
        UpdateCharacters();
        if (knocked_out && !players[0]->knocked_out)
            players[0]->hp = players[0]->max_hp;
        ResolveAttacks();
        ResolvePush();
        AdvanceCharacters();
    }
    FinishFrame();
    if (players[0]->round_ready & players[1]->round_ready)
        SetPhase(kFight);
    return 0;
}

int CBattleManagerStory::UpdateDialogue() {
    ClearInputs();
    if (info->slide_time < 30)
        ++info->slide_time;
    if (!g_StoryManager->Update())
        SetPhase(kFight);
    UpdateCharacters();
    ResolvePush();
    AdvanceCharacters();
    FinishFrame();
    return 0;
}
