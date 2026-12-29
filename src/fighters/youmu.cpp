#include "fighters/youmu.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Youmu, YoumuObject>;

Youmu::Youmu(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Youmu, YoumuObject>(this);
}

void Youmu::ResetRound() {
    shadow_offset = -6.0f;
    current_pose.frame = 0;
    current_pose.collision_limit = 0;
    companion_spawned = false;
    companion_busy = false;
    suppress_card_gain = echo_time = companion_delay = companion_command = 0;
    split_line_angle = split_line_origin.y = split_line_origin.x = 0.0f;
    split_line_active = false;
    CharacterEx::ResetRound();
}

void Youmu::UpdateState() {
    current_pose.frame = attack_frame;
    current_pose.position.x = position.x;
    current_pose.position.y = position.y;
    current_pose.center.x = center.x;
    current_pose.center.y = center.y;
    current_pose.direction = direction;
    current_pose.scale.x = scale.x;
    current_pose.scale.y = scale.y;
    current_pose.rotation.x = rotation.x;
    current_pose.rotation.y = rotation.y;
    current_pose.rotation.z = rotation.z;

    poses.push_front(current_pose);
    if (poses.size() > 60)
        poses.pop_back();
    current_pose.collision_limit = 0;
    CharacterEx::UpdateState();
}
