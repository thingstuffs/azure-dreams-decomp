#include "common.h"
#include "shared/town_object.h"
#include "shared/object_node.h"
#include "town/map/object_setup.h"
#include "town/scene/list_setup.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "slus.h"
#include "town/map/object.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/map/state.h"

/* Sets up a semi-transparent prop object: its interaction script, three animation sources, collider and starting
 * sprite. */
void init_default_sprite_object(TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    sprite->flags |= SPRITE_SHADE_TEXTURE | SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    NODE_HEADER(actor)->update_callback = cycle_prop_animation_until_done;
    actor->state_callback = NULL;
    actor->creation_argument.script = default_prop_interaction_script;
    register_node(NODE_HEADER(actor), project_sprite_chain);

    actor->tail.sprite_prop.reset = town_object_defaults[0];
    actor->tail.sprite_prop.activate = town_object_defaults[1];
    actor->tail.sprite_prop.after_activation = town_object_defaults[2];
    init_scene_collider_face_no_carry(&actor->collider.head, position, default_prop_scene_bounds);
    select_sprite_source_entry(sprite, town_object_defaults[2], 0);
}
