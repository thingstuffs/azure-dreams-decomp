#include "common.h"

#include "town/person/jump_motion.h"
#include "town/person/motion.h"

/* Update jump motion with an initial vertical velocity of -10. */
void set_initial_jump_velocity(TownObjectRecord *jump_state, ObjectPosition *body, struct SpriteFrameState *sprite) {
    update_jump_motion(jump_state, body, sprite, -0xA);
}
