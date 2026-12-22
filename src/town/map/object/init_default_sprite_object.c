#include "common.h"
#include "shared/object_node.h"
#include "town/map/object_setup.h"
#include "town/scene/list_setup.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "records/Rec_D_80082E80.h"
#include "town/map/animated_prop.h"
#include "engine/node.h"
#include "slus.h"
#include "town/map/object.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/map/state.h"



/* Initializes the object with default data and updates its associated state. */
void init_default_sprite_object(TownPropAnimationActor *actor, ObjectPosition *position, SpriteFrameState *sprite)
{
    sprite->flags |= 0x1C;
    NODE_HEADER(actor)->update_callback = cycle_prop_animation_until_done;
    actor->unk_50 = 0;
    actor->interaction_script = default_prop_interaction_script;
    register_node(NODE_HEADER(actor), project_sprite_chain);

    actor->sources[0] = town_object_defaults[0];
    actor->sources[1] = town_object_defaults[1];
    actor->sources[2] = town_object_defaults[2];
    init_scene_node_mode_3(&actor->scene, position, default_prop_scene_bounds);
    select_record_entry_and_value(sprite, town_object_defaults[2], 0);
}
