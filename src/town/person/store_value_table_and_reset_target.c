#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"

#include "town/system/person_idle_dispatch.h"
#include "town/person/position.h"
#include "town/person.h"
#include "town/system.h"
 /* Slot contract: loading images do not establish one callee contract. */

/* Store the value table, apply the selected value to the target, and clear its status byte. */
void store_value_table_and_reset_target(TownObjectRecord *object, SpriteFrameState *sprite, void **value_table) {
    object->direction_animations = value_table;
    clear_animation_hold_and_select_sprite_frame(object, sprite, object->direction_animations[get_facing_sector(object->heading)], 0);
    sprite->frame_ticks = 0;
}
