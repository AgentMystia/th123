#define TH123_TEST_REAL_EFFECT_PATTERNS
#include "../battle/test_support.h"
#include "../support/direct_input_stub.h"
#include "io/resource_reader.h"

namespace {

const char kPatternPath[] = "data/character/sample/back/effect.pat";

class PatternFile {
public:
    PatternFile() : file("sample.pat") {
        assert(file.IsOpen());
    }

    void Byte(int value) { Write(static_cast<char>(value)); }
    void Short(int value) { Write(static_cast<short>(value)); }
    void Int(int value) { Write(value); }

    void Image(int index) {
        char name[128] = {};
        wsprintfA(name, "spell%03d.bmp", index);
        assert(file.Write(name, sizeof(name)) && file.GetWriteSize() == sizeof(name));
    }

    void Alias(int key, int target) {
        Int(-1);
        Int(key);
        Int(target);
    }

    void Sequence(int id, bool loop, int frames) {
        Int(id);
        Byte(loop);
        Int(frames);
    }

    void Frame(int texture, char type) {
        Int(texture);
        Short(7);
        Short(9);
        Short(32);
        Short(28);
        Short(14);
        Short(-9);
        Short(3);
        Byte(type);
    }

    void Style(int version, short blend) {
        Short(blend);
        Byte(0x80);
        Byte(0x44);
        Byte(0x55);
        Byte(0x66);
        Short(75);
        if (version >= 5) {
            Short(125);
        }
        Short(-1);
        Short(45);
        Short(-90);
    }

private:
    template <class T> void Write(T value) {
        assert(file.Write(&value, sizeof(value)) && file.GetWriteSize() == sizeof(value));
    }

    CFileWriter file;
};

void WritePattern(int version, short blend) {
    PatternFile input;
    input.Byte(version);
    input.Short(2);
    input.Image(0);
    input.Image(1);
    input.Int(8);
    input.Alias(200, 201);
    input.Alias(201, 100);
    input.Alias(100, 300);
    input.Alias(202, 999);
    input.Sequence(100, false, 0);
    input.Sequence(300, false, 1);
    input.Frame(1, FrameData::kDoubleSize);
    input.Sequence(100, false, 1);
    input.Frame(0, FrameData::kActualSize);
    input.Sequence(-2, true, 2);
    input.Frame(0, FrameData::kStyled);
    input.Style(version, blend);
    input.Frame(0, FrameData::kActualSize);
}

template <class T>
void CheckPatterns(int version, short blend, BlendMode expected) {
    WritePattern(version, blend);
    capture = Capture();
    capture.spell_backgrounds = 1;
    CEffectManager<T> manager;
    manager.textures.assign(3, TextureHandle());
    manager.Load(kPatternPath, 0);
    assert(capture.spell_requests == 2 && manager.textures.size() == 2);
    assert(manager.textures[0] == 222 && !manager.textures[1]);

    // The replacement changes the map entry, leaving the earlier deque node alive.
    assert(manager.data.size() == 4 && manager.data.front().frames.empty());
    PatternData& first = manager.data[2];
    PatternData& second = manager.data[3];
    assert(!first.previous && first.next == &second && !first.loop);
    assert(second.previous == &first && second.next == &first && second.loop);
    assert(manager.patterns.size() == 4 && manager.patterns[100] == &first);
    assert(manager.patterns[200] == &first && manager.patterns[201] == &first);
    assert(manager.patterns[300] == &manager.data[1]);
    assert(manager.patterns.find(202) == manager.patterns.end());

    assert(manager.data[1].frames[0].texture == 1 && first.frames.size() == 1);
    const FrameData& plain = first.frames.front();
    assert(plain.type == FrameData::kActualSize && !plain.style && !plain.texture);
    assert(plain.x == 7 && plain.y == 9 && plain.width == 32 && plain.height == 28);
    assert(plain.origin_x == 14 && plain.origin_y == -9 && plain.duration == 3);
    assert(second.frames.size() == 2 && second.frames[0].type == FrameData::kStyled);
    const FrameStyle& style = *second.frames[0].style;
    assert(style.blend == expected && style.color == 0x80445566);
    assert(style.scale.x == 0.75f && style.scale.y == (version >= 5 ? 1.25f : 0.75f));
    assert(style.rotation.x == -1 && style.rotation.y == 45 && style.rotation.z == -90);
    assert(second.frames[1].duration == 3 && !second.frames[1].style);
    manager.Clear();
    assert(capture.releases == 1 && manager.textures.empty());
}

void TestEmptyCharacterFrames() {
    // The loader copies an empty prototype, then populates each frame separately.
    CharacterFrameData prototype;
    std::vector<CharacterFrameData> frames(2, prototype);
    CharacterFrameData& first = frames[0];
    assert(first.type == FrameData::kDoubleSize && !first.style && !first.duration);
    assert(!first.damage && !first.knockback_y && !first.frame_flags && !first.attack_flags);
    assert(!first.pushbox && !first.anchor_x && !first.effect_y && !first.unknown_a0[2]);
    assert(first.hit_edges.empty() && first.hitboxes.empty() && first.hurtboxes.empty());
    first.hurtboxes.resize(1);
    first.hitboxes.resize(1);
    first.hit_edges.push_back(0);
    assert(prototype.hurtboxes.empty() && frames[1].hurtboxes.empty());
    assert(frames[1].hitboxes.empty() && frames[1].hit_edges.empty());
}

void TestPlayback() {
    WritePattern(5, 1);
    capture = Capture();
    capture.spell_backgrounds = 2;
    CEffectManager<CSelectObject> manager;
    manager.Load(kPatternPath, 2);
    assert(manager.pool.free_slots.size() == 2);
    EffectObjectBase* object = manager.Create(200, 50, 100, 1, -1, 0);
    assert(object->pattern == &manager.data[2] && object->frame_count == 1);
    assert(!object->NextSequence());
    assert(object->pattern == &manager.data[3] && object->frame_count == 2);
    assert(object->frame_data->style->blend == kBlendAdd && object->duration == 3);
    manager.Clear();
    assert(manager.active.empty() && capture.releases == 2);
}

} // namespace

bool ScopedResource::Open(const char* path) {
    assert(!reader && !strcmp(path, kPatternPath));
    reader = new CFileReader("sample.pat");
    if (reader->IsOpen()) {
        return true;
    }
    delete reader;
    reader = 0;
    return false;
}

int main() {
    // The test runner starts in a fresh directory.
    CEffectManager<CSelectObject> missing;
    missing.textures.push_back(222);
    missing.Load(kPatternPath, 0);
    assert(missing.data.empty() && missing.patterns.empty());
    assert(missing.textures.size() == 1 && missing.textures.front() == 222);
    missing.Clear();

    CheckPatterns<CSelectObject>(4, 0, kBlendAlpha);
    CheckPatterns<EffectObject>(5, 1, kBlendAdd);
    CheckPatterns<WeatherEffectObject>(5, 2, kBlendSubtract);
    CheckPatterns<InfoEffectObject>(5, 0, kBlendAlpha);
    TestEmptyCharacterFrames();
    TestPlayback();
    return 0;
}
