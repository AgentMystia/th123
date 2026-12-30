#pragma once

#include "fighters/tenshi_object_skills.h"
#include "background/manager.h"
#include "battle/weather.h"

namespace tenshi_objects {

__forceinline void DarkenColumn(Object& o) {
    if (o.channels.red >= 133) {
        o.channels.red -= 5;
        o.channels.green -= 5;
    } else {
        o.channels.red = 128;
        o.channels.green = 128;
    }
}

__forceinline void LightenColumn(Object& o) {
    if (o.channels.red <= 250) {
        o.channels.red += 5;
        o.channels.green += 5;
    } else {
        o.channels.red = 255;
        o.channels.green = 255;
    }
}

__forceinline void ColumnTint(Object& o, bool check_stage) {
    if (check_stage) {
        if (g_VisibleWeather == 19 && g_StageId != 6) {
            DarkenColumn(o);
        } else {
            LightenColumn(o);
        }
    } else if (g_VisibleWeather != 19) {
        LightenColumn(o);
    } else {
        DarkenColumn(o);
    }
}

__forceinline void ColumnDust(Object& o) {
    if (o.sequence_time % 8 == 0) {
        float args[3];
        args[1] = 20;
        args[2] = 4;
        args[0] = static_cast<float>(RandomRange(360));
        if (args[0] >= 0 && args[0] <= 180) {
            o.Spawn(815, o.position.x, 0, o.direction, 1, args, 3);
        } else {
            o.Spawn(815, o.position.x, 0, o.direction, -1, args, 3);
        }
    }
}

__forceinline void SetColumnHeight(Object& o, float height) {
    o.SetGroundHeight(static_cast<float>(o.sequence * 160), o.sequence * 160 + 159.0f, height);
}

__forceinline void FollowColumn(Object& o, bool falling_hit) {
    if (o.position.y < o.fighter->unknown_890[o.sequence]) {
        if (o.action_data[0] == 0) {
            o.collision = Object::kNoContact;
            o.collision_limit = 1;
            o.action_data[0] = 1;
            StoneDust(o);
        }
        o.speed.y = (o.fighter->unknown_890[o.sequence] - o.position.y) * 0.5f;
        if (o.speed.y > 60) {
            o.speed.y = 60;
        }
        if (o.speed.y < 1) {
            o.collision_limit = 0;
            o.speed.y = 0;
            o.action_data[0] = 0;
            o.position.y = o.fighter->unknown_890[o.sequence];
        }
    } else if (o.position.y > o.fighter->unknown_890[o.sequence]) {
        if (o.action_data[0] == 0) {
            o.collision_limit = falling_hit ? 1 : 0;
            o.action_data[0] = 1;
            StoneDust(o);
        }
        o.speed.y = (o.fighter->unknown_890[o.sequence] - o.position.y) * 0.5f;
        if (o.speed.y < -60) {
            o.speed.y = -60;
        }
        if (o.speed.y > -1) {
            if (falling_hit) {
                o.collision_limit = 0;
            }
            o.speed.y = 0;
            o.action_data[0] = 0;
            o.position.y = o.fighter->unknown_890[o.sequence];
        }
    }
    if (falling_hit) {
        if (o.position.y == 0) {
            o.channels.alpha = 0;
        } else {
            o.channels.alpha = 255;
        }
    }
    o.position.x = o.sequence * 160 + 80.0f;
    SetColumnHeight(o, o.position.y);
}

__forceinline void DropColumn(Object& o) {
    ColumnDust(o);
    if (o.speed.y > 0) {
        o.speed.y = 0;
    }
    o.speed.y -= 0.25f;
}

__forceinline void FollowGuard(Object& o, float y) {
    o.position.x = o.fighter->position.x + o.direction * 57;
    o.position.y = o.fighter->position.y + y;
}

} // namespace tenshi_objects
