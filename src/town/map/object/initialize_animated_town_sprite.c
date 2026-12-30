#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/menu/effect.h"
#include "shared/slus_callbacks.h"
#include "shared/town_object.h"

#include "town/system/clear_object_status_and_dispatch_target_api.h"
#include "engine/node.h"
#include "town.h"

/* Clear the state callback, select the town sprite's starting frame and register it for drawing. Set the update to
 * animate or retire the object. */
#include "town/menu/object_setup.h"
#include "town/system.h"

void init_animated_town_sprite(TownObjectRecord *object, ObjectPosition *unused_position,
                               struct SpriteFrameState *sprite) {
    TownAnimationSource source;

    NODE_HEADER(object)->update_callback = &retire_object_or_animate_sprite;
    object->state_callback = NULL;
    source.frames = town_resource_object_sprite_sources;
    clear_animation_hold_and_select_sprite_frame(object, sprite, source, 0);
    register_node_if_unregistered(object, (project_sprite_chain));
}
