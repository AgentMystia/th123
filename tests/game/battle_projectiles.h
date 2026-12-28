#pragma once

namespace {

class ContactObject : public CharacterObject {
public:
    explicit ContactObject(Fighter& player) {
        owner = controller = &player;
        opponent = player.opponent;
        position.x = 800;
        position.y = 0;
        direction = player.direction;
        action = 0;
        collision_limit = 2;
        pattern = &current_pattern;
        attack_frame = &current_frame;
        current_frame.hurtboxes.push_back(body);
        player.objects->Active().push_back(this);
    }

    virtual ~ContactObject() { owner->objects->Active().remove(this); }
    virtual void InitializeAction() { assert(false); }
    virtual void Update() { assert(false); }

    CharacterFrameData current_frame;
    CharacterPatternData current_pattern;
};

void TestObjectContacts() {
    // Both objects are targets but neither has an attacking box. Their
    // move priorities still determine how the clash consumes hits.
    for (int priority = 1; priority <= 3; ++priority) {
        ContactPair pair;
        pair.left.collision_limit = 0;
        ContactObject a(pair.left), b(pair.right);
        a.pattern->move_lock = 2;
        b.pattern->move_lock = static_cast<short>(priority);
        pair.battle.ResolveAttacks();
        assert(a.collision == (priority < 2 ? 8 : 4));
        assert(b.collision == (priority > 2 ? 8 : 4));
        assert(a.collision_limit == 1 && b.collision_limit == 1);
        assert(pair.battle.attackers[0].empty() && pair.battle.attackers[1].empty());
        assert(pair.battle.targets[0].size() == 1 && pair.battle.targets[1].size() == 1);
    }
    {
        // The parent misses. The child consumes one of its three hits.
        // CopyCollision must carry the same cost to a different starting limit.
        ContactPair pair;
        pair.left.collision_limit = 0;
        ContactObject parent(pair.left), child(pair.left), target(pair.right);
        AddHitbox(parent.current_frame);
        AddHitbox(child.current_frame);
        parent.position.x = 900;
        parent.children.push_back(&child);
        child.parent = &parent;
        child.collision_limit = 3;
        target.hp = 500;
        target.current_frame.frame_flags = AttackFrame::kDestructible;
        pair.battle.ResolveAttacks();
        assert(target.hp == 380 && target.snapshot.hp == 500);
        assert(parent.collision == 9 && child.collision == 9);
        assert(parent.collision_limit == 1 && child.collision_limit == 2);
        assert(parent.hit_stop == 5 && child.hit_stop == 5);
        assert(pair.battle.attackers[0].size() == 1 && pair.battle.targets[0].size() == 2);
        assert(pair.battle.projectiles[0].size() == 1);
    }
    {
        ContactPair pair;
        pair.left.collision_limit = 0;
        ContactObject mirror(pair.left), shot(pair.right), child(pair.right);
        shot.children.push_back(&child);
        child.parent = &shot;
        mirror.current_frame.frame_flags = AttackFrame::kReflector;
        shot.current_frame.attack_flags = AttackFrame::kProjectile;
        pair.battle.ResolveAttacks();
        assert(mirror.reflections == 1 && shot.reflections == 1 && child.reflections == 1);
        assert(shot.owner == &pair.right && child.owner == &pair.right);
        assert(shot.controller == &pair.left && child.controller == &pair.left);
        assert(shot.direction == 1 && child.direction == 1);
        assert(shot.opponent == &pair.right && child.opponent == &pair.right);
        // The next frame sorts contacts by controller despite the original
        // manager still owning the active list.
        pair.battle.ResolveAttacks();
        assert(pair.battle.targets[0].size() == 3 && pair.battle.targets[1].empty());
        assert(shot.reflections == 1 && child.reflections == 1);
    }
}

void TestAttackResolution() {
    IEffectManager* previous_effects = g_EffectManager;
    CInfoManagerBase* previous_hud = g_InfoManager;
    ContactEffects effects;
    g_EffectManager = &effects;
    g_GameMode = kVersusPlayerMode;
    g_WeatherId = Character::kNoWeather;
    {
        ContactHud hud;
        TestDoubleHit(effects);
        TestHitModifiers();
        TestReactions();
        TestArmorAndPractice();
        TestGrazeThresholds();
        TestGuards(hud);
        TestObjectContacts();
        TestDefenseWindows();
    }
    g_InfoManager = previous_hud;
    g_EffectManager = previous_effects;
}

} // namespace
