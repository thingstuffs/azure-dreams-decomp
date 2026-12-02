#include "common.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "town/player/scene_action_setup.h"
#include "town/player.h"
#include "town/player/record.h"
#include "town/player/state.h"

/* Advances and refreshes the state, then processes it when its increment is nonnegative. */
void advance_player_state(struct TownObjectRecord *context, ObjectPosition *position, SpriteFrameState *updateData) {
    position->z.v += position->velocity_z.v;
    add_vertical_gravity(position);
    if (position->velocity_z.v >= 0) {
        /* One source serves the player routine and its person copies. Observed calls enter person copies, whose
         * link binds this call to initializers of the person record. The cast spells the player copy's callee. */
        initialize_player_linked_record((TownPlayerRecord *)context, position, updateData);
    }
}
