#include "common.h"
#include "town/data.h"
#include "shared/object_node.h"
#include "town/scene/animation.h"
#include "town/scene/effect.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"

/* Create a hidden wheel pickup with the supplied coin data and motion, using the image for its denomination. */
void old_wheel_create_bouncing_pickup(BettingCoin *source_data, ObjectPosition *source_motion) {
    ObjectNodeHeader *object;
    ObjectNodeHeader *allocated;
    BettingCoin *payload;
    SpriteFrameState *part;
    const u8 *interaction_script;

    allocated = old_minigame_allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    interaction_script = devkit_score_empty_interaction_script;
    object = allocated;
    if (object != NULL) {
        payload = NODE_BODY(object);
        *payload = *source_data;
        object->update_callback = old_wheel_update_bouncing_pickup;
        *object->position = *source_motion;
        old_minigame_register_node(object, old_minigame_project_sprite_chain);
        part = object->sprite;
        part->scale_x = part->scale_y = ONE;
        part->source = score_object_images[source_data->kind];
        part->frame_index = 0;
        part->frame_ticks = 0;
        part->color.word = COLOR_NEUTRAL;
        part->flags |= SPRITE_HIDDEN;
        payload->interaction_script = interaction_script;
        func_8023FA58(&payload->scene, object->position, old_wheel_pickup_bounds);
    }
}
