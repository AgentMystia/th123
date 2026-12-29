#include "fighters/komachi.h"

// A spirit can be collected by the opening frames of action 412 or detonated
// during the short window set by the fighter. Its replacement depends on its type.
bool KomachiObject::TriggerSpirit() {
    float args[3];
    if (fighter->action == 412 && fighter->sequence <= 1 && action == 826) {
        args[0] = 0;
        args[1] = 1;
        args[2] = 3;
        Spawn(826, position.x, position.y, direction, 1, args, 3);
        return true;
    }
    if (fighter->spirit_trigger_time) {
        args[0] = 0;
        args[1] = 1;
        if (action == 830) {
            args[2] = 6;
            Spawn(830, position.x, position.y, direction, 1, args, 3);
            args[1] = 0.2f;
            args[2] = 7;
            Spawn(830, position.x, position.y, direction, 1, args, 3);
            return true;
        }
        if (action == 855) {
            args[2] = 2;
            Spawn(855, position.x, position.y, direction, 1, args, 3);
            args[1] = 0.2f;
            args[2] = 2;
            Spawn(826, position.x, position.y, direction, 1, args, 3);
            return true;
        }
        args[1] = 0.2f;
        args[2] = 2;
        Spawn(826, position.x, position.y, direction, 1, args, 3);
        args[2] = 1;
        Spawn(826, position.x, position.y, direction, 1, args, 3);
        return true;
    }
    return false;
}
