#include "dungeon/effect/jittering.h"
#include "dungeon/effect.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "engine/node.h"
#include "dungeon/effect/screen.h"

/* Create a positioned effect and set its animation and lifetime parameters. */
ObjectNodeHeader *create_jittering_effect(ObjectNodeHeader *previous, s32 x, s32 y, s32 z, ObjectPosition *position,
                                          struct SpritePartCommand *command, s16 blend_selector, ObjectPosition *anchor,
                                          s32 phase) {
    ObjectNodeHeader *node;
    ObjectPosition *effect_position;
    JitterEffectBody *jitter;
    SpriteFrameState *render;
    node = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &previous->next);
    if (node != NULL) {
        s32 blend_mode;

        node->update_callback = jitter_effect_position_and_fade;
        register_node(node, draw_linked_segment_aligned_quads);
        effect_position = node->position;
        effect_position->x.w.i = position->x.w.i;
        effect_position->y.w.i = position->y.w.i;
        effect_position->z.w.i = position->z.w.i;
        jitter = NODE_BODY(node);
        effect_position->velocity_x.w.i = x;
        jitter->base_position[0] = x;
        effect_position->velocity_y.w.i = y;
        jitter->base_position[1] = y;
        effect_position->velocity_z.w.i = z;
        jitter->base_position[2] = z;
        render = node->sprite;
        render->source = command;
        render->scale_x = render->scale_y = ONE;
        render->color.word = COLOR_NEUTRAL;
        blend_mode = blend_selector;
        if (blend_mode != TRAIL_BLEND_OPAQUE) {
            render->tpage_abr = (blend_mode - 1) << TPAGE_BLEND_SHIFT;
            render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        }
        jitter->fade_step = 8;
        jitter->fade = 0x80;
        jitter->anchor = anchor;
        jitter->phase = phase;
    }
    return node;
}
