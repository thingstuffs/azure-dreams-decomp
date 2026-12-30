#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_delay_views.h"
#include "town/player/motion.h"
#include "town/person.h"
#include "town/player/effect.h"

/* Install tick_random_radial_spawns, set Z from the signed variant in 16.16 format and set the timer to five. */
void start_random_radial_spawns(TownObjectRecord *object, ObjectPosition *position,
                                struct SpriteFrameState *unused_sprite) {
    NODE_HEADER(object)->update_callback = tick_random_radial_spawns;
    position->z.v = (s8)object->variant << 16;
    object->timer = 5;
}
