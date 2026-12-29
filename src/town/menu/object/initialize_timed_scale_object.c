#include "common.h"
#include "town/menu/effect.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_effect_views.h"


#include "town/system/clear_object_status_and_dispatch_target_api.h"
#include "town/menu/object.h"
#include "engine/node.h"
#include "town/menu.h"
#include "town/system.h"


/* Set up the object's sprite at Z 0, draw it and start initialize_randomized_scale_timer for it. */
void initialize_timed_scale_object(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite) {
    TownAnimationSource source;

    NODE_HEADER(object)->update_callback = &run_record_handler_if_active;
    source.frames = timed_scale_object_sprite_sources;
    clear_animation_hold_and_select_sprite_frame(object, sprite, source, 0);
    register_node_if_unregistered(object, project_sprite_chain);
    position->z.w.i = 0;
    initialize_randomized_scale_timer(object, position, sprite);
}
