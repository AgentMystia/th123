#pragma once

#include "battle/character_object_manager.h"
#include "battle/object_manager.h"

// Each fighter owns the pool of objects it spawned. An individual object's
// controller can change during a match without moving it to another pool.
template <class Fighter, class Object>
class CharacterObjectManager : public ICharacterObjectManager,
                               public TObjectManagerBase<Object, CharacterObject> {
public:
    explicit CharacterObjectManager(Fighter* owner);

    virtual CharacterObject* Create(CharacterObject* parent, Character* controller, short action,
                                    float x, float y, char direction, char layer,
                                    const float* parameters, int count);
    virtual void ClearObjects();
    virtual void BeginFrame();
    virtual void Update();
    virtual void Draw(char layer);
    virtual void DrawShadows();
    virtual void DrawCollision();
    virtual void ReplaceOpponent(Character* previous, Character* next);
    virtual std::list<CharacterObject*>& Active();

    Fighter* owner;
};
