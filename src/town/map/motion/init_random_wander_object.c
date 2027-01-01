#include "common.h"
#include "shared/town_object.h"
#include "shared/object_node.h"
#include "town/map/object_setup.h"
#include "town/scene/list_setup.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "slus.h"
#include "town/map/motion.h"
#include "town/map.h"
#include "town/map/paired_actor_motion_g00645.h"

/* Set up a randomly wandering object: its update and draw callbacks, direction 2, collider, sprite and interaction
 * script. */
void init_random_wander_object(TownObjectRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite) {
    NODE_HEADER(body)->update_callback = update_random_idle_wander;
    body->state_callback = NULL;
    register_node(NODE_HEADER(body), project_sprite_chain);
    body->tail.wander.direction = 2;
    init_scene_script_collider(&body->collider.head, position, town_map_actor_bounds);
    select_sprite_source_entry(sprite, random_wander_direction_sprite_sources[body->tail.wander.direction], 0);
    body->creation_argument.script = random_wander_interaction_script_pointer;
}
