#include "common.h"
#include "shared/object_node.h"
#include "town/map/object_setup.h"
#include "town/scene/list_setup.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "slus.h"
#include "town/map/motion.h"
#include "town/map.h"
#include "town/map/paired_actor_motion_g00645.h"

extern struct SpriteSourceEntry *random_wander_direction_sprite_sources[4];

/* Initialize the object state, motion, and animation. */
void init_random_wander_object(void *object_data, ObjectPosition *motion, struct SpriteFrameState *anim) {
    TownWanderBody *object = object_data;
    NODE_HEADER(object)->update_callback = update_random_idle_wander;
    object->unk_50 = 0;
    register_node(NODE_HEADER(object), project_sprite_chain);
    object->direction = 2;
    init_scene_node_mode_1(&object->scene, motion, town_map_motion_defaults);
    select_record_entry_and_value(anim, random_wander_direction_sprite_sources[object->direction], 0);
    object->interaction_script = random_wander_interaction_script_pointer;
}
