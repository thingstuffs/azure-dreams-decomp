#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"

#include "town/system/sprite_animation_hold_and_frame_selection.h"
#include "town/person/position.h"
#include "town/person.h"
#include "town/system.h"

/* Stores the direction animations, starts the one for the heading and restarts its frame ticks. */
void store_value_table_and_reset_target(TownObjectRecord *object, SpriteFrameState *sprite,
                                        TownAnimationSource *direction_animations) {
    object->direction_animations = direction_animations;
    clear_animation_hold_and_select_sprite_frame(object, sprite,
                                                 object->direction_animations[get_facing_sector(object->heading)], 0);
    sprite->frame_ticks = 0;
}
