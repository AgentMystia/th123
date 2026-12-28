#include "test_support.h"

#include "battle/pattern.h"
#include "core/character_id.h"
#include "core/character_name.h"
#include "framework/asset_mode.h"
#include "../support/direct_input_stub.h"
#include "io/file.h"
#include "io/ini.h"
#include "io/resource_reader.h"
#include "texture/palette.h"

AssetMode g_AssetMode;
Palette g_Palette;
std::deque<CharacterPatternData> g_CommonCharacterPatternData;

static const char* expected_path;
static const char* expected_palette;
static int palette_loads;

// The test runner supplies an empty working directory. Serve only the small
// synthetic pattern below, through the ordinary loose-file reader.
bool ResourceReader::Open(const char* path) {
    assert(!reader && !strcmp(path, expected_path));
    reader = new CFileReader("sample.pat");
    if (reader->IsOpen()) {
        return true;
    }
    delete reader;
    reader = 0;
    return false;
}

bool AssetMode::LoadPalette(const char* path, Palette* palette, unsigned char depth) {
    assert(palette == &g_Palette && depth == 16);
    assert(!strcmp(path, expected_palette));
    ++palette_loads;
    return true;
}

namespace {

class PatternFile {
public:
    PatternFile() : out("sample.pat") {
        assert(out.IsOpen());
    }

    void Byte(int n) { Put(static_cast<char>(n)); }
    void Short(int n) { Put(static_cast<short>(n)); }
    void Int(int n) { Put(n); }

    void Image() {
        const char name[128] = "backA000.bmp";
        assert(out.Write(name, sizeof(name)));
    }

    void Alias(int id, int target) {
        Int(-1);
        Int(id);
        Int(target);
    }

    void Sequence(int id, bool loop, int frames) {
        Int(id);
        Short(10);
        Short(20);
        Byte(loop);
        Int(frames);
    }

    void PlainFrame(int version) {
        Int(0);
        for (int i = 0; i < 6; ++i) {
            Short(0); // Source rectangle and origin
        }
        Short(5);
        Byte(FrameData::kActualSize);
        for (int i = 0; i < 19; ++i) {
            Short(0); // Frame properties and knockback
        }
        Short(2);
        Byte(3);
        Int(0);
        Int(0);
        Byte(0); // No pushbox
        Byte(0);
        Byte(0);
        if (version >= 4) {
            for (int i = 0; i < 6; ++i) {
                Int(i);
            }
            Short(20);
            Short(21);
            Short(22);
        }
    }

    void StyledFrame(int version) {
        Int(0); // Local texture index
        Short(1);
        Short(2);
        Short(40);
        Short(50);
        Short(-8);
        Short(9);
        Short(4);
        Byte(FrameData::kStyled);
        Short(1); // Additive
        Byte(0x65);
        Byte(0x43);
        Byte(0x21);
        Byte(0x10);
        Short(150);
        if (version >= 5) {
            Short(75);
        }
        Short(-30);
        Short(12);
        Short(90);

        Short(250);
        Short(85);
        Short(10);
        for (int i = 0; i < 12; ++i) {
            Short(i + 1);
        }
        Short(125);
        Short(-50);
        Short(21);
        Short(22);
        Short(0x1133);
        Byte(0x22);
        Int(CharacterFrameData::kExtraHurtbox);
        Int(CharacterFrameData::kStandBlock);

        Byte(1);
        BoxValues(10);
        Byte(1);
        BoxValues(20);
        Byte(2);
        BoxValues(30);
        Byte(0);
        BoxValues(40);
        Byte(1);
        BoxValues(50);
        if (version >= 4) {
            for (int i = 0; i < 6; ++i) {
                Int(i + 100);
            }
            for (int i = 0; i < 6; ++i) {
                Byte(i + 110);
            }
        }
    }

private:
    template <class T> void Put(T value) {
        assert(out.Write(&value, sizeof(value)) && out.GetWriteSize() == sizeof(value));
    }

    void BoxValues(int start) {
        for (int i = 0; i < 4; ++i) {
            Int(start + i);
        }
    }

    CFileWriter out;
};

void TestCommon() {
    expected_path = "data/character/common/common.pat";
    expected_palette = "data/character/common/palette000.bmp";

    LoadCommonPatterns();
    assert(g_CommonCharacterPatterns.empty() && !palette_loads);
    {
        PatternFile file;
        file.Byte(4);
        file.Short(0);
        file.Int(7);
        file.Alias(100, 101);
        file.Alias(202, 201);
        file.Alias(201, 100);
        file.Alias(203, 999);
        file.Sequence(101, false, 0);
        file.Sequence(100, false, 0);
        file.Sequence(-2, true, 0);
    }
    LoadCommonPatterns();
    assert(palette_loads == 1 && g_CommonCharacterPatternData.size() == 3);
    CharacterPatternData& first = g_CommonCharacterPatternData[1];
    CharacterPatternData& second = g_CommonCharacterPatternData.back();
    assert(first.action_lock == 10 && first.move_lock == 20);
    assert(!first.previous && first.next == &second && !first.loop);
    assert(second.previous == &first && second.next == &first && second.loop);
    // Reverse resolution links the alias chain. The missing target adds no key.
    assert(g_CommonCharacterPatterns.size() == 4);
    // 100 already has its own action, so the alias to 101 cannot replace it.
    assert(g_CommonCharacterPatterns[100] == &first);
    assert(g_CommonCharacterPatterns[101] == &g_CommonCharacterPatternData.front());
    assert(g_CommonCharacterPatterns[201] == &first && g_CommonCharacterPatterns[202] == &first);
    g_CommonCharacterTextures.push_back(TextureHandle(222));
    ReleaseCommonPatterns();
    assert(g_CommonCharacterTextures.empty() && g_CommonCharacterPatternData.empty());
    assert(g_CommonCharacterPatterns.empty() && capture.releases == 1);
}

void TestStyledFrame(int version) {
    expected_path = "data/character/utsuho/utsuho.pat";
    expected_palette = version == 5 ? "data/character/utsuho/palette003b.bmp"
                                    : "data/character/utsuho/palette003.bmp";
    if (version == 5) {
        CFileWriter config("configex123.ini");
        const char contents[] = "[etc]\r\nlimit=1\r\n";
        assert(config.IsOpen() && config.Write(contents, sizeof(contents) - 1));
    }
    {
        PatternFile file;
        file.Byte(version);
        file.Short(1);
        file.Image();
        file.Int(1);
        file.Sequence(300, false, 2);
        file.StyledFrame(version);
        file.PlainFrame(version);
    }
    std::map<int, CharacterPatternData*> patterns;
    std::deque<CharacterPatternData> sequences;
    std::vector<TextureHandle> textures;
    CharacterPatternData prior;
    textures.push_back(TextureHandle(111));
    patterns[300] = &prior;
    LoadCharacterPatterns("utsuho", 3, &patterns, &sequences, &textures);
    assert(textures.size() == 2 && textures[0] == 111 && textures[1] == 222);
    assert(sequences.size() == 1 && patterns[300] == &sequences.front());
    const CharacterPatternData& sequence = sequences.front();
    assert(!sequence.previous && sequence.next == &sequence && sequence.frames.size() == 2);
    const CharacterFrameData& plain = sequence.frames.back();
    assert(plain.type == FrameData::kActualSize && plain.duration == 5);
    assert(!plain.style && !plain.pushbox && plain.hurtboxes.empty());
    assert(plain.hitboxes.empty() && plain.hit_edges.empty());
    assert(plain.hit_level == 2 && plain.combo_flags == 3);
    if (version >= 4) {
        assert(plain.effect_y == 5 && plain.unknown_a0[2] == 22);
    }

    const CharacterFrameData& frame = sequence.frames.front();
    assert(frame.duration == 4 && frame.texture == 1);
    assert(frame.origin_x == -8 && frame.origin_y == 9);
    assert(frame.x == 1 && frame.y == 2 && frame.width == 40 && frame.height == 50);
    assert(frame.damage == 250 && frame.rate == 85 && frame.chip_damage == 10);
    assert(frame.style && frame.style->blend == kBlendAdd && frame.style->color == 0x65432110);
    assert(frame.style->scale.x == 1.5f && frame.style->scale.y == (version >= 5 ? 0.75f : 1.5f));
    assert(frame.style->rotation.x == -30 && frame.style->rotation.z == 90);
    assert(frame.spirit_damage == 1 && frame.limit == 4);
    assert(frame.attacker_hit_stop == 5 && frame.defender_hit_stop == 6);
    assert(frame.attacker_block_stop == 7 && frame.defender_block_stop == 8);
    assert(frame.hit_card_gain == 9 && frame.block_card_gain == 10);
    assert(frame.air_hit_action == 11 && frame.ground_hit_action == 12);
    assert(frame.hit_sound == 21 && frame.hit_effect == 22);
    assert(frame.knockback_x == 1.25f && frame.knockback_y == -0.5f);
    assert(frame.hit_level == 0x33 && frame.combo_flags == 0x22);
    assert(frame.pushbox && frame.pushbox->x1 == 10);
    assert(frame.hitboxes.size() == 2 && frame.hurtboxes.size() == 2);
    assert(frame.hurtboxes[0].x1 == 30 && frame.hitboxes[1].y2 == 43);
    assert(!frame.hit_edges[0] && frame.hit_edges[1]->lower_y == 53);
    if (version >= 4) {
        assert(frame.anchor_x == 100 && frame.effect_y == 105 && frame.unknown_a0[2] == 0x7372);
    }
}

} // namespace

int main() {
    g_CharacterNames[kUtsuho] = "utsuho";
    TestCommon();
    TestStyledFrame(3);
    TestStyledFrame(4);
    TestStyledFrame(5);
    assert(palette_loads == 4);
    return 0;
}
