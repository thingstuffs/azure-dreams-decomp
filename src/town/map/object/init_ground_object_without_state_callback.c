#include "common.h"
#include "shared/object_node.h"
#include "town/scene/list_setup.h"
#include "shared/sprite_frame_state.h"
#include "town/map/motion_defaults_data.h"
#include "shared/dungeon_effect_views.h"
#include "town/map.h"
#include "town/player/object.h"
#include "town/scene.h"

/* Sets up an object at Z 0 with a mode 3 collider of the default bounds, updated by
 * retire_object_on_check_or_callback. */
void init_ground_object_without_state_callback(TownObjectRecord *record_data, ObjectPosition *position,
                                               struct SpriteFrameState *unused_sprite) {
    NODE_HEADER(record_data)->update_callback = &retire_object_on_check_or_callback;
    record_data->state_callback = NULL;
    init_scene_collider_face_no_carry(&record_data->collider.head, position, &town_default_node_bounds);
    position->z.v = 0;
}
