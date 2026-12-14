#include "common.h"
#include "town/person/jump_motion.h"

/* Start the registered jump with a vertical velocity of -15. */
void move_flag_object_with_step_minus_15(TownObjectRecord *object, struct ObjectPosition *motion, struct SpriteFrameState *sprite) {
    func_800CD158(object, motion, sprite, -15);
}
