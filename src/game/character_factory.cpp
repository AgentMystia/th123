#include "game/character_manager.h"

#include "battle/player_info.h"
#include "core/character_id.h"
#include "input/progress.h"
#include "fighters/roster.h"

// The caller has resolved the random selection and supplies a valid fighter ID.
// The case order is also VC8's order for construction and exception cleanup.
void CharacterManager::Create(unsigned int slot, PlayerInfo* player) {
    Character* character = 0;
    switch (player->character) {
    case kReimu:
        character = new Reimu(player);
        break;
    case kMarisa:
        character = new Marisa(player);
        break;
    case kSakuya:
        character = new Sakuya(player);
        break;
    case kYoumu:
        character = new Youmu(player);
        break;
    case kAlice:
        character = new Alice(player);
        break;
    case kPatchouli:
        character = new Patchouli(player);
        break;
    case kRemilia:
        character = new Remilia(player);
        break;
    case kYuyuko:
        character = new Yuyuko(player);
        break;
    case kYukari:
        character = new Yukari(player);
        break;
    case kSuika:
        character = new Suika(player);
        break;
    case kAya:
        character = new Aya(player);
        break;
    case kUdonge:
        character = new Udonge(player);
        break;
    case kKomachi:
        character = new Komachi(player);
        break;
    case kIku:
        character = new Iku(player);
        break;
    case kTenshi:
        character = new Tenshi(player);
        break;
    case kChirno:
        character = new Chirno(player);
        break;
    case kMeirin:
        character = new Meirin(player);
        break;
    case kSanae:
        character = new Sanae(player);
        break;
    case kSuwako:
        character = new Suwako(player);
        break;
    case kUtsuho:
        character = new Utsuho(player);
        break;
    case kNamazu:
        character = new Namazu(player);
        break;
    }
    character->LoadResources();
    slots[slot] = character;
    GetGameProgress()->MarkCharacterSeen(player->character);
}
