#pragma once

#include "battle/collision.h"
#include "battle/environment.h"

#include <list>

struct MatchSetup;
class AttackObject;
class Character;
class CInfoManagerBase;
class CInfoManagerStory;

// Dynamic push boxes retain fractional coordinates until intersection.
struct FloatBox {
    float x1, y1, x2, y2;
};

TH123_SIZE(FloatBox, 0x10);

// The same dispatch slots are used by versus, arcade and story modes.
class CBattleManagerBase : public Environment {
public:
    enum Phase {
        kIntro, kRoundStart, kFight, kRoundEnd,
        kMatchEnd = 5, kResults, kExit
    };

    CBattleManagerBase();
    virtual ~CBattleManagerBase();
    virtual void Load(MatchSetup* match) = 0;
    virtual void Reset() {}
    virtual int Update() = 0;

    // The main loop dispatches phases 0, 1, 2, 3, 5, 6 and 7 in this order.
    virtual int UpdateIntro() = 0;
    virtual int UpdateRoundStart() = 0;
    virtual int UpdateFight() = 0;
    virtual int UpdateRoundEnd() = 0;
    virtual int UpdateMatchEnd() = 0;
    virtual int UpdateResults() = 0;
    virtual int UpdateExit() = 0;
    virtual void KnockOut(Character* player) = 0;
    virtual void ScoreRound() = 0;
    virtual void SetPhase(int next) = 0;
    virtual void Draw();
    virtual void AdvanceFrame();
    virtual void UpdateInputs() = 0;

    void InitializePlayers();

    // Simulation phases can insert collisions between these two passes.
    void UpdateCharacters();
    void AdvanceCharacters();
    void FinishFrame();
    void ClearAttackInputs();
    void ClearInputs();

    // The sign masks returned by Contains and Crosses are either 0 or -1.
    int Contains(const Box& box, const BoxEdges& edges, int x, int y);
    int Crosses(int ax, int ay, int bx, int by, int cx, int cy, int dx, int dy);
    int Intersect(const Box& diagonal, const BoxEdges& edges, const Box& box);
    int Intersect(const Box& first, const BoxEdges& first_edges,
                  const Box& second, const BoxEdges& second_edges);
    int OverlapPushbox(AttackObject* attacker, AttackObject* target);
    int OverlapAttack(AttackObject* attacker, AttackObject* target);
    int OverlapHurtboxes(AttackObject* first, AttackObject* second);

    // A group consists of its root attack and any attached children.
    bool Clash(AttackObject* first, AttackObject* second);
    bool DamageObject(AttackObject* attacker, AttackObject* target);
    bool ReflectObject(AttackObject* attacker, AttackObject* target);
    bool DamageGroup(AttackObject* attacker, AttackObject* target);
    bool ReflectGroup(AttackObject* attacker, AttackObject* target);

    bool Parry(AttackObject* attacker, Character* target);
    bool Graze(AttackObject* attacker, Character* target);
    void BreakGuard(AttackObject* attacker, Character* target);
    bool Guard(AttackObject* attacker, Character* target);
    bool WrongGuard(AttackObject* attacker, Character* target);
    bool CheckGuard(AttackObject* attacker, Character* target);
    void ApplyDamage(AttackObject* attacker, Character* target, int base_damage,
                     int rate, short hits, bool scale);
    void ApplyHit(AttackObject* attacker, Character* target);
    bool CheckCharacter(AttackObject* attacker, Character* target);

    void ResolveObjectClashes();
    void ResolveObjectHits();
    void HitCharacter(AttackObject* attacker, Character* target);
    void ResolveAttacks();
    void ResolvePush();

    void DrawWorld();

    void ResetCombo(Character* attacker, Character* target);
    void ResetOverlap();
    void IncludeOverlap(const Box& first, const Box& second);
    void IncludeOverlap(const FloatBox& first, const FloatBox& second);
    void IncludeOverlap(const Box& first, const BoxEdges& edges, const Box& second);
    void IncludeOverlap(const Box& first, const BoxEdges& first_edges,
                        const Box& second, const BoxEdges& second_edges);
    void CreateContactEffect(short id, char direction);
    void WorldBox(Character* player, const Box& box, FloatBox& result);
    int Intersect(const FloatBox& first, const FloatBox& second);

    unsigned int phase_frame;
    // The HUD sets this flag on the cue that ends the round introduction.
    int fight_ready;
    Character* players[2];
    unsigned char unknown_14[8];
    Box overlap;
    // Each side collects candidates for one collision pass. The character
    // and object managers retain ownership of the objects in these lists.
    typedef std::list<AttackObject*> Contacts;
    Contacts attackers[2];
    Contacts targets[2];
    Contacts projectiles[2];
    int hp_delta[2];
    int card_delta[2];
    int outcome;
    int phase;
};

TH123_SIZE(CBattleManagerBase, 0x8c);
TH123_OFFSET(CBattleManagerBase, phase_frame, 0x04);
TH123_OFFSET(CBattleManagerBase, fight_ready, 0x08);
TH123_OFFSET(CBattleManagerBase, players, 0x0c);
TH123_OFFSET(CBattleManagerBase, overlap, 0x1c);
TH123_OFFSET(CBattleManagerBase, attackers, 0x2c);
TH123_OFFSET(CBattleManagerBase, targets, 0x44);
TH123_OFFSET(CBattleManagerBase, projectiles, 0x5c);
TH123_OFFSET(CBattleManagerBase, hp_delta, 0x74);
TH123_OFFSET(CBattleManagerBase, card_delta, 0x7c);
TH123_OFFSET(CBattleManagerBase, outcome, 0x84);
TH123_OFFSET(CBattleManagerBase, phase, 0x88);

class CBattleManagerStory : public CBattleManagerBase {
public:
    enum { kDialogue = 4 };
    enum { kStoryKnockout = 2, kTimeout = 3 };

    virtual void Load(MatchSetup* match);
    virtual void Reset();
    virtual int Update();

    virtual int UpdateIntro();
    virtual int UpdateRoundStart();
    virtual int UpdateFight();
    virtual int UpdateRoundEnd();
    virtual int UpdateMatchEnd();
    virtual int UpdateResults();
    virtual int UpdateExit() { return 1; }
    virtual void KnockOut(Character* player);
    virtual void ScoreRound();
    virtual void SetPhase(int next);
    virtual void Draw();
    virtual void AdvanceFrame();
    virtual void UpdateInputs();

    int UpdateDialogue();
    void RestartAfterContinue();
    void StartOpponent();

    CInfoManagerStory* info;
    // Paired transition codes 0..2 and 3..5 share the recovery timing.
    // Values from 10 select an intermission in the current script.
    char transition;
    bool player_down; // Latched until the opponent changes cards.
    unsigned char unknown_92[2];
    int damage_penalty;
    int time_score;
    int card_score;
    int remaining_continues;
    bool continued;
};

TH123_SIZE(CBattleManagerStory, 0xa8);
TH123_OFFSET(CBattleManagerStory, info, 0x8c);
TH123_OFFSET(CBattleManagerStory, transition, 0x90);
TH123_OFFSET(CBattleManagerStory, player_down, 0x91);
TH123_OFFSET(CBattleManagerStory, damage_penalty, 0x94);
TH123_OFFSET(CBattleManagerStory, card_score, 0x9c);
TH123_OFFSET(CBattleManagerStory, remaining_continues, 0xa0);
TH123_OFFSET(CBattleManagerStory, continued, 0xa4);

extern CBattleManagerBase* g_BattleManager;
