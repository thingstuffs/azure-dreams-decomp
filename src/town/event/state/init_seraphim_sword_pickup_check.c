#include "common.h"
#include "shared/object_node.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_effect_views.h"
#include "town/event/state.h"
#include "town/player/object.h"
#include "town/map.h"

/* Sets up the object to set F_guy_sword_pickup and leave once the player has the Seraphim sword, and sets its Z to
 * 0. */
void init_seraphim_sword_pickup_check(TownObjectRecord *object, ObjectPosition *position,
                                      struct SpriteFrameState *unused_sprite) {
    NODE_HEADER(object)->update_callback = retire_object_on_check_or_callback;
    object->state_callback = &set_guy_sword_pickup_flag;
    position->z.v = 0;
}
