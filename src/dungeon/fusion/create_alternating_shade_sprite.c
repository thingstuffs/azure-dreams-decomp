#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/object.h"
#include "dungeon/actor/alternating_shade.h"
#include "dungeon/globals.h"

/* Create an additive sprite that alternates bright and dim shades as it fades over 32 ticks. */
struct ObjectNodeHeader *create_alternating_shade_sprite(s16 x, s16 y, s16 z, s32 size) {
    ObjectNodeHeader *object;
    ObjectPosition *position;
    SpriteFrameState *render_data;
    AlternatingShadeBody *effect_data;
    s16 saved_size;

    saved_size = size;

    object = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (object != NULL) {
        object->update_callback = alternate_effect_shade_and_decay;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = z;
        render_data = object->sprite;
        render_data->source = &visual_object_sprite_data;
        render_data->color.word = COLOR_NEUTRAL;
        render_data->scale_x = render_data->scale_y = saved_size;
        render_data->tpage_abr = BLEND_ADD;
        render_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_data = NODE_BODY(object);
        effect_data->ticks_left = 32;
        effect_data->intensity = COLOR_NEUTRAL_LEVEL;
    }
    return object;
}
