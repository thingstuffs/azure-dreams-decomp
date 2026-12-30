#include "common.h"
#include "shared/town_object.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_effect_views.h"
#include "town.h"
#include "town/event/state.h"
#include "town/player/object.h"

/* Sets up the object to set F_ultima_egg_pickup and leave once the player has the egg, and sets its Z to 0. */
void init_hikewne_egg_pickup_check(TownObjectRecord *object, ObjectPosition *position,
                                   struct SpriteFrameState *unused_sprite) {
    NODE_HEADER(object)->update_callback = &retire_object_on_check_or_callback;
    object->state_callback = &set_ultima_egg_pickup_flag;
    position->z.v = 0;
}
