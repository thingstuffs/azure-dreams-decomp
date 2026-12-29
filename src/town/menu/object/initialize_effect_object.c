#include "town.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "town/menu/effect.h"
#include "engine/node.h"
#include "town/menu/object.h"

#include "town/system/clear_object_status_and_dispatch_target_api.h"
#include "town/system.h"

/* Install finalize_checked_object_or_fallback, clear the animation hold, select the first effect frame and register
 * the sprite for drawing. */
void initialize_effect_object(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    TownAnimationSource source;

    NODE_HEADER(object)->update_callback = &finalize_checked_object_or_fallback;
    source.frames = checked_effect_object_sprite_sources;
    clear_animation_hold_and_select_sprite_frame(object, sprite, source, 0);
    register_node_if_unregistered(object, project_sprite_chain);
}
