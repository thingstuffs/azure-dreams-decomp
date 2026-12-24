#include "dungeon/effect/screen/transform_shade_and_queue_model_quads.h"
#include "shared/game_work.h"
#include "dungeon/effect/screen.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libc.h"
#include "dungeon/data.h"


/* Spawn two pairs of effects at random offsets around the source. */
void spawn_paired_random_effects(ObjectNodeHeader *parent, s16 effect_param, s32 render_param)
{
    s32 remaining;
    ObjectNodeHeader *effect;
    MotionRecord *effect_data;
    SpriteFrameState *render_data;
    for (remaining = 2; remaining > 0; remaining--) {
        effect = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &parent->next);
        if (effect != 0) {
            effect->update_callback = paired_random_effect_callback;
            register_node(effect, project_sprite_chain);
            effect_data = NODE_BODY(effect);
            effect->position->x.w.i =
                (parent->position->x.w.i + (rand() & 0x3F)) - 0x20;
            effect->position->y.w.i =
                (parent->position->y.w.i + (rand() & 0x3F)) - 0x20;
            effect->position->z.w.i =
                (parent->position->z.w.i + (rand() & 0x3F)) - 0x20;
            render_data = effect->sprite;
            render_data->source = paired_random_effect_sprite_commands;
            render_data->scale_x = render_data->scale_y = ONE;
            render_data->color.word = render_param;
            render_data->depth_bias = 8;
            effect_data->direction = effect_param;
            effect_data->speed = (rand() & 0xFF) | 0x80;
        }
    }
    for (remaining = 2; remaining > 0; remaining--) {
        effect = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &parent->next);
        if (effect != 0) {
            effect->update_callback = paired_random_effect_callback;
            register_node(effect, queue_linked_visible_rectangle_copies);
            effect_data = NODE_BODY(effect);
            effect->position->x.w.i =
                (parent->position->x.w.i + (rand() & 0x3F)) - 0x20;
            effect->position->y.w.i =
                (parent->position->y.w.i + (rand() & 0x3F)) - 0x20;
            effect->position->z.w.i =
                (parent->position->z.w.i + (rand() & 0x3F)) - 0x20;
            effect_data->copy.width = 0x20;
            effect_data->copy.height = 0x20;
            effect_data->copy.delta_x = 1;
            effect_data->copy.delta_y = 0;
            effect_data->direction = effect_param;
            effect_data->speed = (rand() & 0xFF) | 0x80;
        }
    }
}
