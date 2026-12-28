#include "battle/character.h"
#include "background/manager.h"
#include "core/character_name.h"
#include "sound/manager.h"

void Character::SetSpellBackground(char index, short duration) {
    background_index = index;
    if (!opponent->background_time && !background_time) {
        g_BackgroundManager->textures[0] = auxiliary_textures[background_index];
        g_BackgroundManager->textures[1] = auxiliary_textures[background_index];
    } else {
        const TextureHandle current = auxiliary_textures[background_index];
        g_BackgroundManager->textures[player_index] = current;
    }
    background_time = duration;
}

void Character::RestoreSpirit() {
    max_spirit = kFullSpirit;
    spirit = kFullSpirit;
    recharge_delay = 0;
    rebuild_progress = 0;
    background_time = 0;
}

void Character::ReplaceOpponent(Character* next) {
    if (opponent) {
        objects->ReplaceOpponent(opponent, next);
    }
    opponent = next;
}

void Character::LoadSounds() {
    char path[MAX_PATH];
    const char* name = CharacterName(character_id);
    for (int i = 0; i < kSoundCount; ++i) {
        if (sounds[i]) {
            g_SoundManager.Release(sounds[i]);
        }
        wsprintfA(path, "data/se/%s/%03d.wav", name, i);
        sounds[i] = g_SoundManager.Load(path);
    }
}

void AttackObject::PlayCharacterSound(unsigned int id) {
    if (id <= Character::kSoundCount - 1) {
        g_SoundManager.Play(sounds[id]);
    }
}

void Character::StartTrail(int duration, char interval, unsigned long mask) {
    trail_time = duration;
    trail.SetInterval(interval);
    trail.SetColorMask(mask);
}
