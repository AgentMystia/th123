#include "fighters/youmu.h"

void YoumuObject::ApplyPose(unsigned int index) {
    const Youmu::Pose& pose = fighter->poses.at(index);
    if (pose.frame != attack_frame) {
        frame_data = attack_frame = pose.frame;
        ApplyFrame();
    }
    // A zero sample leaves the companion's existing contact state intact.
    if (pose.collision_limit) {
        collision_limit = pose.collision_limit;
        collision = kNoContact;
    }
    position.x = pose.position.x;
    position.y = pose.position.y;
    center.x = pose.center.x;
    center.y = pose.center.y;
    scale.x = pose.scale.x;
    scale.y = pose.scale.y;
    rotation.x = pose.rotation.x;
    rotation.y = pose.rotation.y;
    rotation.z = pose.rotation.z;
    direction = pose.direction;
}
