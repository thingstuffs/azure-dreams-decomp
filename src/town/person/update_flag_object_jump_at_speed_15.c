#include "common.h"
#include "town/person/jump_motion.h"

/* Start the registered jump with a vertical velocity of -15. */
void update_flag_object_jump_at_speed_15(TownObjectRecord *object, struct ObjectPosition *position,
                                         struct SpriteFrameState *sprite) {
    update_jump_motion_b(object, position, sprite, -15);
}
