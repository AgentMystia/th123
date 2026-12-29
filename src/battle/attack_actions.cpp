#include "battle/attack_object.h"
#include "battle/battle_manager.h"

void AttackObject::ApplyDamage(int base_damage, int rate, short hits, bool scale) {
    g_BattleManager->ApplyDamage(this, opponent, base_damage, rate, hits, scale);
}

void AttackObject::SetExtraBox(int x1, int y1, int x2, int y2,
                               short angle, short pivot_x, short pivot_y) {
    if (!extra_box)
        extra_box = new ExtraBox;
    if (x1 > x2) {
        extra_box->box.x1 = x2;
        extra_box->box.x2 = x1;
    } else {
        extra_box->box.x1 = x1;
        extra_box->box.x2 = x2;
    }
    if (y1 > y2) {
        extra_box->box.y1 = y2;
        extra_box->box.y2 = y1;
    } else {
        extra_box->box.y1 = y1;
        extra_box->box.y2 = y2;
    }
    extra_box->angle = angle;
    extra_box->pivot_x = pivot_x;
    extra_box->pivot_y = pivot_y;
}
