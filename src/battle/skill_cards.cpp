#include "battle/character.h"

namespace {

// The card ID selects a row and column at compile time. Each command
// occupies one column and has three or four mutually exclusive variants.
template <int Columns, int Rows, int Index>
__forceinline void Learn(CharacterEx& player) {
    ++player.base_skill_levels[Index];
    if (player.base_skill_levels[Index] == 0) {
        player.base_skill_levels[Index] = 1;
    }
    if (player.base_skill_levels[Index] >= Character::kMaxSkillLevel + 1) {
        player.base_skill_levels[Index] = Character::kMaxSkillLevel;
    }

    // Only the current variant of a command stays active.
    const int column = Index % Columns;
    if (Index != column) {
        player.base_skill_levels[column] = -1;
    }
    if (Index != column + Columns) {
        player.base_skill_levels[column + Columns] = -1;
    }
    if (Index != column + Columns * 2) {
        player.base_skill_levels[column + Columns * 2] = -1;
    }
    if (Rows == 4 && Index != column + Columns * 3) {
        player.base_skill_levels[column + Columns * 3] = -1;
    }
}

__forceinline void FinishLearning(CharacterEx& player) {
    player.CreateEffect(71, player.position.x, player.position.y + 100, player.direction, 1);
    player.CreateEffect(
        130 + player.base_skill_levels[player.hand[0].id - Character::kFirstSkillCard],
        player.position.x, player.position.y, 1, 1);
    player.UseCard(0, 0, 60);
    player.ReduceCardWeather();
    player.UpdateSkills();
}

} // namespace

void CharacterEx::UseFourColumnSkill() {
    switch (hand[0].id) {
    case 100: Learn<4, 4, 0>(*this); break;
    case 101: Learn<4, 4, 1>(*this); break;
    case 102: Learn<4, 4, 2>(*this); break;
    case 103: Learn<4, 4, 3>(*this); break;
    case 104: Learn<4, 4, 4>(*this); break;
    case 105: Learn<4, 4, 5>(*this); break;
    case 106: Learn<4, 4, 6>(*this); break;
    case 107: Learn<4, 4, 7>(*this); break;
    case 108: Learn<4, 4, 8>(*this); break;
    case 109: Learn<4, 4, 9>(*this); break;
    case 110: Learn<4, 4, 10>(*this); break;
    case 111: Learn<4, 4, 11>(*this); break;
    case 112: Learn<4, 4, 12>(*this); break;
    case 113: Learn<4, 4, 13>(*this); break;
    case 114: Learn<4, 4, 14>(*this); break;
    case 115: Learn<4, 4, 15>(*this); break;
    }
    FinishLearning(*this);
}

void CharacterEx::UseFiveColumnSkill() {
    switch (hand[0].id) {
    case 100: Learn<5, 3, 0>(*this); break;
    case 101: Learn<5, 3, 1>(*this); break;
    case 102: Learn<5, 3, 2>(*this); break;
    case 103: Learn<5, 3, 3>(*this); break;
    case 104: Learn<5, 3, 4>(*this); break;
    case 105: Learn<5, 3, 5>(*this); break;
    case 106: Learn<5, 3, 6>(*this); break;
    case 107: Learn<5, 3, 7>(*this); break;
    case 108: Learn<5, 3, 8>(*this); break;
    case 109: Learn<5, 3, 9>(*this); break;
    case 110: Learn<5, 3, 10>(*this); break;
    case 111: Learn<5, 3, 11>(*this); break;
    case 112: Learn<5, 3, 12>(*this); break;
    case 113: Learn<5, 3, 13>(*this); break;
    case 114: Learn<5, 3, 14>(*this); break;
    }
    FinishLearning(*this);
}
