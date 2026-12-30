#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/event/object_setup.h"
#include "town/event.h"
#include "town/data.h"
#include "town/event/state.h"

/* Assign the town actor's animation table and use its mode to choose the sprite commands and initialize the
 * collider. */
void init_actor_animation_and_mode_state(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object->animation_tables.bands = &town_object_animation_table;
    select_object_state_by_mode(object, position, sprite, town_object_default_sprite_commands,
                                town_object_alternate_sprite_commands, &town_object_collision_bounds);
}
