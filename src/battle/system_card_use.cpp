#include "battle/cancel.h"

namespace {

__forceinline void PrepareCard(CharacterEx& player, short next_action) {
    player.action_data[0] = player.hand[0].id;
    player.rotation.z = 0;
    player.ResetInputHistory();
    player.SetAction(next_action);
}

__forceinline void PayCard(CharacterEx& player) {
    player.UseCard(0, 0, 60);
    player.ReduceCardWeather();
}

__forceinline void Flash(CharacterEx& player) {
    player.CreateEffect(71, player.position.x, player.position.y + 100, player.direction, 1);
}

__forceinline bool ConsumeCard(CharacterEx& player, short next_action) {
    player.rotation.z = 0;
    PayCard(player);
    player.ResetInputHistory();
    player.SetAction(next_action);
    return true;
}

} // namespace

bool CharacterEx::TrySystemCard(int lock) {
    if ((input.vertical != 0 || input.horizontal != 0) &&
        lock <= patterns->find(690)->second->action_lock &&
        hand[0].id >= kFirstSkillCard && hand[0].id <= kLastSkillCard && CanCancelAction(*this)) {
        rotation.z = 0;
        ResetInputHistory();
        SetAction(690);
        return true;
    }
    // Several cards start the same action at different lock thresholds.
    // The original checks 17 in both groups and keeps the ordered lookups.
    if ((hand[0].id == 2 || hand[0].id == 4 || hand[0].id == 5 ||
         hand[0].id == 6 || hand[0].id == 10 || hand[0].id == 14 ||
         hand[0].id == 17 || hand[0].id == 18 || hand[0].id == 19) &&
        lock <= 0 && CanCancelAction(*this)) {
        PrepareCard(*this, 691);
        PayCard(*this);
        Flash(*this);
        return true;
    }
    if ((hand[0].id == 7 || hand[0].id == 16 || hand[0].id == 17 || hand[0].id == 20) &&
        lock <= 50 && CanCancelAction(*this)) {
        PrepareCard(*this, 691);
        PayCard(*this);
        Flash(*this);
        return true;
    }
    if (hand[0].id == 8 && lock <= 50 && CanCancelAction(*this)) {
        PrepareCard(*this, 697);
        PayCard(*this);
        return true;
    }
    if (hand[0].id == 11 && lock <= 50 && CanCancelAction(*this)) {
        PrepareCard(*this, 698);
        PayCard(*this);
        Flash(*this);
        return true;
    }
    if (hand[0].id == 3 && lock <= 50 && CanCancelAction(*this)) {
        PrepareCard(*this, kDashForward);
        SpendSpirit(400, 300);
        PayCard(*this);
        Flash(*this);
        card_dash = true;
        return true;
    }
    if (lock <= ActionLock(696) && hand[0].id == 13 &&
        action >= kFirstGuard && action <= kLastGroundGuard && CanCancelAction(*this)) {
        return ConsumeCard(*this, 696);
    }
    // Card 12 spends spirit without consuming the hand. Each copy cuts
    // the recharge delay by 20, down to a floor of 80.
    if (!guard_push_used && hand[0].id == 12 && action >= kFirstGuard &&
        action <= kAirGuardAction && CanCancelAction(*this)) {
        ResetInputHistory();
        int delay = 160;
        if (cards > 0) {
            for (int i = 0; i < cards; ++i) {
                if (hand[i].id == 12) {
                    delay -= 20;
                    if (delay < 80) {
                        delay = 80;
                    }
                }
            }
        }
        SpendSpirit(200, delay);
        guard_push = 15;
        guard_push_used = true;
        if (action >= 154 && action <= kLastGroundGuard) {
            CreateEffect(71, position.x, position.y + 50, direction, 1);
        } else {
            Flash(*this);
        }
        return true;
    }
    // Card 0 clears input history before consuming the card. The last
    // three cards clear it afterwards.
    if (lock <= ActionLock(695) && hand[0].id == 0 && CanCancelAction(*this)) {
        rotation.z = 0;
        ResetInputHistory();
        PayCard(*this);
        SetAction(695);
        return true;
    }
    if (lock <= 50 && hand[0].id == 1 && CanCancelAction(*this)) {
        return ConsumeCard(*this, 694);
    }
    if (lock <= 50 && hand[0].id == 15 && CanCancelAction(*this)) {
        return ConsumeCard(*this, 693);
    }
    if (lock <= 50 && hand[0].id == 9 && CanCancelAction(*this)) {
        return ConsumeCard(*this, 692);
    }
    return false;
}
