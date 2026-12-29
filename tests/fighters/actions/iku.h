#pragma once

namespace {

struct IkuEffects : CEffectManager<EffectObject> {
    IkuEffects() : calls(0) {}

    virtual EffectObjectBase* Create(short id, float x, float y, char direction, char layer,
                                     AnimationObject* owner) {
        assert(owner && id == 69 && layer == 1);
        assert(x == owner->position.x && y == owner->position.y + 100);
        assert(direction == owner->direction);
        ++calls;
        return 0;
    }

    int calls;
};

void TestIku() {
    Setup setup(kIku);
    SequenceTrace<Iku> fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 6, -5);
    CheckFlight(fighter, 217, 10, 95);
    CheckGroundAttack(fighter);

    fighter.skill_levels[1] = 3;
    fighter.SetAction(520);
    assert(fighter.count == 2 && fighter.visits[0] == 1 && fighter.visits[1] == 2);
    assert(fighter.sequence == 2 && fighter.duration == 7);
    fighter.count = 0;
    fighter.skill_levels[9] = 2;
    fighter.SetAction(530);
    assert(!fighter.count && fighter.objects->Active().empty());
    fighter.skill_levels[9] = 3;
    fighter.SetAction(531);
    assert(fighter.count == 1 && fighter.visits[0] == 4 && fighter.duration == 9);
    assert(fighter.objects->Active().size() == 1);
    const CharacterObject& shot = *fighter.objects->Active().front();
    assert(shot.position.x == fighter.position.x && shot.position.y == fighter.position.y + 100);
    assert(shot.layer == 1 && shot.direction == fighter.direction && shot.action == 821);
    assert(!shot.parameters[0] && !shot.parameters[1] && shot.parameters[2] == 4);

    IkuEffects effects;
    g_EffectManager = &effects;
    fighter.SetAction(608);
    assert(!fighter.pending_time_stop);
    assert(!effects.calls);
    for (short i = 3; i <= 4; ++i) {
        fighter.count = 0;
        fighter.pending_time_stop = 0;
        fighter.SetSequence(i);
        fighter.InitializeAction();
        assert(fighter.pending_time_stop == 10);
        assert(fighter.collision_limit == (i == 3 ? 1 : 4));
    }
    assert(effects.calls == 2);
    g_EffectManager = 0;
}

} // namespace
