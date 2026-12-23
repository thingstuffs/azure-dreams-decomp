#include "common.h"
#include "town/data.h"
#include "shared/object_node.h"
#include "town/scene/animation.h"
#include "town/scene/effect.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"

extern const u8 devkit_score_empty_interaction_script[];

/* Create an object, copy its two records, and initialize rendering state. */
void create_bouncing_score_sprite(BouncingScoreBody *source_data, ObjectPosition *source_motion)
{
    ObjectNodeHeader *object;
    ObjectNodeHeader *allocated;
    BouncingScoreBody *payload;
    SpriteFrameState *part;
    const u8 *interaction_script;

    allocated = allocate_flagged_object_node_800373DC(0x136);
    interaction_script = devkit_score_empty_interaction_script;
    object = allocated;
    if (object != 0) {
        payload = NODE_BODY(object);
        *payload = *source_data;
        object->update_callback = animate_bouncing_score_object;
        *object->position = *source_motion;
        register_node_8003BC18(object, score_sprite_draw_callback_address);
        part = object->sprite;
        part->scale_x = part->scale_y = ONE;
        part->source = score_object_images[source_data->kind];
        part->frame_index = 0;
        part->frame_ticks = 0;
        part->color.word = COLOR_NEUTRAL;
        part->flags |= SPRITE_HIDDEN;
        payload->interaction_script = interaction_script;
        func_8023FA58(payload->work, object->position, score_sprite_bounds);
    }
}
