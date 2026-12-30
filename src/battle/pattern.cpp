#include "battle/pattern.h"

#include "battle/pattern_read.h"
#include "core/character_id.h"
#include "core/character_name.h"
#include "framework/asset_mode.h"
#include "io/ini.h"
#include "texture/palette.h"

#include <cstddef>
#include <cstring>
#include <list>

CharacterPatternData::CharacterPatternData(const CharacterPatternData& other)
    : frames(other.frames), action_lock(other.action_lock), move_lock(other.move_lock) {
    // These members have no values yet when a new pattern enters the deque.
    // Preserve their storage without evaluating the flag or dereferencing links.
    std::memcpy(&loop, &other.loop, sizeof(loop));
    std::memcpy(&previous, &other.previous, sizeof(previous));
    std::memcpy(&next, &other.next, sizeof(next));
}

namespace {

typedef std::map<int, CharacterPatternData*> Patterns;

using PatternRead::Read;

__forceinline void ReadProperties(ResourceReader& input, CharacterFrameData& frame, short& value) {
    Read(input, &frame.damage, 2);
    Read(input, &frame.rate, 2);
    Read(input, &frame.chip_damage, 2);
    Read(input, &frame.spirit_damage, 2);
    Read(input, &frame.recovery_delay, 2);
    Read(input, &frame.stagger_damage, 2);
    Read(input, &frame.limit, 2);
    Read(input, &frame.attacker_hit_stop, 2);
    Read(input, &frame.defender_hit_stop, 2);
    Read(input, &frame.attacker_block_stop, 2);
    Read(input, &frame.defender_block_stop, 2);
    Read(input, &frame.hit_card_gain, 2);
    Read(input, &frame.block_card_gain, 2);
    Read(input, &frame.air_hit_action, 2);
    Read(input, &frame.ground_hit_action, 2);
    Read(input, &value, 2);
    frame.knockback_x = value / 100.0f;
    Read(input, &value, 2);
    frame.knockback_y = value / 100.0f;
    Read(input, &frame.hit_sound, 2);
    Read(input, &frame.hit_effect, 2);
    // The third encoded byte replaces the second byte of the pair.
    unsigned char* bytes = reinterpret_cast<unsigned char*>(&frame);
    Read(input, bytes + offsetof(CharacterFrameData, hit_level), 2);
    Read(input, &frame.combo_flags, 1);
    Read(input, &frame.frame_flags, 4);
    Read(input, &frame.attack_flags, 4);
}

__forceinline void ReadBoxes(ResourceReader& input, CharacterFrameData& frame) {
    char count;
    Read(input, &count, 1);
    if (count) {
        frame.pushbox = new Box;
        Read(input, frame.pushbox, sizeof(Box));
    }
    Read(input, &count, 1);
    frame.hurtboxes.assign(count, Box());
    for (int i = 0; i < count; ++i) {
        Read(input, &frame.hurtboxes[i], sizeof(Box));
    }
    Read(input, &count, 1);
    frame.hitboxes.assign(count, Box());
    frame.hit_edges.assign(count, 0);
    for (int i = 0; i < count; ++i) {
        Read(input, &frame.hitboxes[i], sizeof(Box));
        char diagonal;
        Read(input, &diagonal, 1);
        if (diagonal) {
            frame.hit_edges[i] = new BoxEdges;
            Read(input, frame.hit_edges[i], sizeof(BoxEdges));
        }
    }
    if (frame.frame_flags & CharacterFrameData::kExtraHurtbox) {
        frame.hurtboxes = frame.hitboxes;
    }
}

__forceinline void ReadSequence(ResourceReader& input, CharacterPatternData*& current,
                                int base_texture, const char& version) {
    Read(input, &current->action_lock, 2);
    Read(input, &current->move_lock, 2);
    Read(input, &current->loop, 1);
    int frames;
    Read(input, &frames, 4);
    current->frames.assign(frames, CharacterFrameData());
    for (int j = 0; j < frames; ++j) {
        CharacterFrameData& frame = current->frames[j];
        short value;
        PatternRead::ReadImage(input, frame, base_texture, version, value);
        ReadProperties(input, frame, value);
        ReadBoxes(input, frame);
        if (version >= 4) {
            // Six 32-bit attachment coordinates are transferred as one block.
            unsigned char* bytes = reinterpret_cast<unsigned char*>(&frame);
            Read(input, bytes + offsetof(CharacterFrameData, anchor_x), 6 * sizeof(int));
            Read(input, frame.unknown_a0, sizeof(frame.unknown_a0));
        }
    }
}

} // namespace

void LoadCharacterPatterns(const char* name, char palette, Patterns* patterns,
                           std::deque<CharacterPatternData>* data,
                           std::vector<TextureHandle>* textures) {
    ResourceReader input;
    char path[MAX_PATH];
    char image[128];
    wsprintfA(path, "data/character/%s/%s.pat", name, name);
    if (!input.Open(path)) {
        return;
    }
    char version;
    Read(input, &version, 1);
    int base_texture = textures->size();
    short texture_count;
    Read(input, &texture_count, 2);
    textures->resize(base_texture + texture_count, TextureHandle());
    wsprintfA(image, "data/character/%s/palette%03d.bmp", name, palette);
    if (!std::strcmp(name, CharacterName(kUtsuho)) && g_Ini.Open("configex123.ini") &&
        g_Ini.ReadInt("etc", "limit") == 1) {
        wsprintfA(image, "data/character/%s/palette%03db.bmp", name, palette);
    }
    g_AssetMode.LoadPalette(image, &g_Palette, 16);
    for (int i = 0; i < texture_count; ++i) {
        char image_path[MAX_PATH];
        Read(input, image, sizeof(image));
        wsprintfA(image_path, "data/character/%s/%s", name, image);
        textures->at(i + base_texture) = g_TextureManager.Load(image_path, 0, 0);
    }

    std::list<int> aliases;
    std::list<int> targets;
    int count;
    Read(input, &count, 4);
    // The file places the first sequence of an action before any continuations.
    CharacterPatternData* first;
    for (int i = 0; i < count; ++i) {
        int action;
        Read(input, &action, 4);
        CharacterPatternData* current;
        switch (action) {
        case -2: {
            // Append to the preceding action and close the loop at its first sequence.
            CharacterPatternData* previous = &data->back();
            data->push_back(CharacterPatternData());
            current = &data->back();
            previous->next = current;
            current->next = first;
            current->previous = previous;
            break;
        }
        case -1: {
            int alias, target;
            Read(input, &alias, 4);
            Read(input, &target, 4);
            aliases.push_back(alias);
            targets.push_back(target);
            continue;
        }
        default: {
            Patterns::iterator found = patterns->find(action);
            if (found != patterns->end()) {
                patterns->erase(found);
            }
            data->push_back(CharacterPatternData());
            first = current = &data->back();
            current->previous = 0;
            current->next = current;
            patterns->insert(std::make_pair(action, current));
        }
        }
        ReadSequence(input, current, base_texture, version);
    }
    // Resolve aliases in reverse order so a target may follow the alias in the file.
    while (!targets.empty()) {
        Patterns::iterator found = patterns->find(targets.back());
        if (found != patterns->end()) {
            patterns->insert(std::pair<int, CharacterPatternData*>(aliases.back(), found->second));
        }
        aliases.pop_back();
        targets.pop_back();
    }
}
