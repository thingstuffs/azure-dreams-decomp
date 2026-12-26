#include "shared/entity.h"
#include "town/minigame/object_setup.h"
#include "slus.h"
#include "engine/graphics.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/vector.h"
#include "engine/node.h"
#include "town/scene/list_setup.h"
#include "town/minigame.h"
#include "town/minigame/object.h"
#include "town/minigame/state.h"
#include "shared/slus_callbacks.h"

struct Dst;
struct Elem;







/* Initialize the object and create a positioned visual child linked to it. */
void initialize_actor_with_visual_child(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *child;
    BoundedMovementObject *child_data;
    SpriteFrameState *child_visual;
    ObjectPosition *child_position;

    NODE_HEADER(object)->update_callback = advance_actor_state_nearby_activation;
    object->state_callback = 0;
    register_node(NODE_HEADER(object), project_sprite_chain);
    position->x.v = WORLD_UNITS(0xF20);
    position->y.v = WORLD_UNITS(0x260);
    position->z.v = 0;
    init_scene_node_mode_1(&object->collider.head, position, &nearby_activation_actor_bounds[0]);
    select_record_entry_and_value(sprite, &nearby_activation_actor_sprite_sources[0], 0);
    object->creation_argument.script = nearby_activation_interaction_script_pointer[0];
    child = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (child != 0) {
        child_data = NODE_BODY(child);
        register_node(child, draw_linked_lit_meshes);
        child_visual = child->sprite;
        child->update_callback = advance_object_bounded_movement_phases;
        child_visual->scale_x = ONE;
        child_visual->scale_y = ONE;
        child_visual->offset_x = 0x1000;
        child_visual->angle_z = 0;
        child_visual->color.word = COLOR_NEUTRAL;
        child_visual->source = 0x75;
        child_position = child->position;
        child_position->x.v = WORLD_UNITS(0xFA0);
        child_position->y.v = WORLD_UNITS(0x230);
        child_position->z.v = 0;
        child_data->linked_object = object;
    }
}

