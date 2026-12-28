#pragma once

#include <list>

class Character;
class CharacterObject;

// Shared dispatch for the per-character sets of spawned objects.
class ICharacterObjectManager {
public:
    virtual ~ICharacterObjectManager() {}
    virtual CharacterObject* Create(CharacterObject* parent, Character* controller, short action,
                                    float x, float y, char direction, char layer,
                                    const float* parameters, int count) = 0;
    virtual void ClearObjects() = 0;
    virtual void BeginFrame() = 0;
    virtual void Update() = 0;
    virtual void Draw(char layer) = 0;
    virtual void DrawShadows() = 0;
    virtual void DrawCollision() = 0;
    virtual void ReplaceOpponent(Character* previous, Character* next) = 0;
    virtual std::list<CharacterObject*>& Active() = 0;
};
