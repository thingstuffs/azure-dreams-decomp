#include "common.h"
#include "shared/object_node.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_effect_views.h"
#include "town/event/state.h"
#include "town/player/object.h"
#include "town/map.h"

/* Initialize the record pointers and clear the associated state field. */
void init_seraphim_sword_pickup_check(TownObjectRecord *record_data, ObjectPosition *position, struct SpriteFrameState *unused_sprite) {
    NODE_HEADER(record_data)->update_callback = retire_object_on_check_or_callback;
    record_data->state_callback = &set_guy_sword_pickup_flag;
    position->z.v = 0;
}
