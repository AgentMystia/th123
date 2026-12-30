#include "battle/effect_manager.h"
#include "battle/attack_object.h"
#include "battle/pattern_read.h"
#include "io/system.h"

#include <cstring>
#include <list>

#ifdef TH123_MATCH_RETAIL_LAYOUT
FrameData::FrameData() {
    // The retail loader clears the complete prototype before assigning the
    // frame vector. Each copied element gets its own virtual table pointer.
    std::memset(this, 0, sizeof(*this));
    type = kDoubleSize;
    style = 0;
}

CharacterFrameData::CharacterFrameData() {
    // Like the simpler effect frame, this is a zeroed prototype. The loader
    // copies it into vector elements before assigning frame-specific pointers.
    std::memset(this, 0, sizeof(*this));
    pushbox = 0;
    hurtboxes.clear();
    hitboxes.clear();
    hit_edges.clear();
}
#else
#include "battle/frame_defaults.h"
#endif

namespace {

typedef std::map<int, PatternData*> Patterns;

using PatternRead::Read;

// The loader fills all three scalar members after adding a sequence. The
// ordinary path also initializes them in the temporary copied by the deque.
#ifdef TH123_MATCH_RETAIL_LAYOUT
typedef PatternData EmptyPattern;
#else
struct EmptyPattern : PatternData {
    EmptyPattern() {
        loop = false;
        previous = next = 0;
    }
};
#endif

__forceinline void ReadSequence(ResourceReader& input, PatternData*& current,
                                const char& version) {
    Read(input, &current->loop, 1);
    int frames;
    Read(input, &frames, 4);
    current->frames.assign(frames, FrameData());
    for (int j = 0; j < frames; ++j) {
        short value;
        PatternRead::ReadImage(input, current->frames[j], 0, version, value);
    }
}

template <class T>
__forceinline void ReadPatterns(CEffectManager<T>& o, const char* path) {
    ResourceReader input;
    if (!input.Open(path)) {
        return;
    }
    char directory[MAX_PATH];
    g_System.SplitPath(path, directory, 0);
    char version;
    Read(input, &version, 1);
    short texture_count;
    Read(input, &texture_count, 2);
    o.textures.assign(texture_count, TextureHandle());
    for (int i = 0; i < texture_count; ++i) {
        char image[128];
        char image_path[MAX_PATH];
        Read(input, image, sizeof(image));
        wsprintfA(image_path, "%s%s", directory, image);
        o.textures.at(i) = g_TextureManager.Load(image_path, 0, 0);
    }

    std::list<int> aliases;
    std::list<int> targets;
    int count;
    Read(input, &count, 4);
    // The file places the first sequence of an action before any continuations.
    PatternData* first;
    for (int i = 0; i < count; ++i) {
        int action;
        Read(input, &action, 4);
        PatternData* current;
        switch (action) {
        case -2: {
            // Append to the preceding action and close the loop at its first sequence.
            PatternData* previous = &o.data.back();
            o.data.push_back(EmptyPattern());
            current = &o.data.back();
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
            Patterns::iterator found = o.patterns.find(action);
            if (found != o.patterns.end()) {
                o.patterns.erase(found);
            }
            o.data.push_back(EmptyPattern());
            first = current = &o.data.back();
            current->previous = 0;
            current->next = current;
            o.patterns.insert(std::make_pair(action, current));
        }
        }
        ReadSequence(input, current, version);
    }
    // Resolve aliases in reverse order so a target may follow the alias in the file.
    while (!targets.empty()) {
        Patterns::iterator found = o.patterns.find(targets.back());
        if (found != o.patterns.end()) {
            o.patterns.insert(std::pair<int, PatternData*>(aliases.back(), found->second));
        }
        aliases.pop_back();
        targets.pop_back();
    }
}

} // namespace

template <>
void CEffectManager<CSelectObject>::LoadPatterns(const char* path) {
    ReadPatterns(*this, path);
}

template <>
void CEffectManager<EffectObject>::LoadPatterns(const char* path) {
    ReadPatterns(*this, path);
}

template <>
void CEffectManager<InfoEffectObject>::LoadPatterns(const char* path) {
    ReadPatterns(*this, path);
}

template <>
void CEffectManager<WeatherEffectObject>::LoadPatterns(const char* path) {
    ReadPatterns(*this, path);
}
