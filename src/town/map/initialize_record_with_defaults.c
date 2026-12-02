#include "common.h"
#include "shared/object_node.h"
#include "town/scene/list_setup.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "shared/dungeon_effect_views.h"
#include "town/map.h"
#include "town/player/object.h"
#include "town/scene.h"
extern M2C_UNK town_default_node_bounds;

   /* arg1 in initialize_record_with_defaults */


/* Initializes the record and context using the default data. */
void initialize_record_with_defaults(TownObjectRecord *record_data, ObjectPosition *placement, struct SpriteFrameState *unused_sprite) {
    ObjectPosition *context = placement;

    NODE_HEADER(record_data)->update_callback = &retire_object_on_check_or_callback;
    record_data->state_callback.as_s32 = 0;
    init_scene_node_mode_3(record_data, context, &town_default_node_bounds);
    context->z.v = 0;
}
