#include "common.h"

#include "town/person/jump_motion.h"
#include "town/person/motion.h"

/* Update jump motion with an initial vertical velocity of -10. */
void update_person_jump_at_speed_10(TownObjectRecord *jump_state, ObjectPosition *position,
                                    struct SpriteFrameState *sprite) {
    update_jump_motion(jump_state, position, sprite, -0xA);
}
