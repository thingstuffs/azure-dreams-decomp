#include "dungeon/effect/jittering.h"
#include "dungeon/effect.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "engine/node.h"

/* Create a positioned effect and set its animation and lifetime parameters. */
ObjectNodeHeader *create_jittering_effect(ObjectNodeHeader *previous, s32 x, s32 y, s32 z, ObjectPosition *position, struct SpritePartCommand *command, s16 frame, ObjectPosition *anchor, s32 phase) {
    ObjectNodeHeader *node;
    ObjectPosition *sprite;
    JitterEffectBody *work;
    SpriteFrameState *render;
    node = allocate_list_node(0x212, &previous->next);
    if (node != 0) {
        s32 index;

        node->update_callback = jitter_effect_position_and_fade;
        register_node(node, draw_linked_segment_aligned_quads);
        sprite = node->position;
        sprite->x.w.i = (u16)position->x.w.i;
        sprite->y.w.i = (u16)position->y.w.i;
        sprite->z.w.i = (u16)position->z.w.i;
        work = NODE_BODY(node);
        sprite->velocity_x.w.i = x;
        work->base_position[0] = x;
        sprite->velocity_y.w.i = y;
        work->base_position[1] = y;
        sprite->velocity_z.w.i = z;
        work->base_position[2] = z;
        render = node->sprite;
        render->source = command;
        render->scale_y = 0x1000;
        render->scale_x = 0x1000;
        render->color.word = 0x808080;
        index = frame;
        if (index != 0) {
            render->tpage_abr = (index - 1) << 5;
            render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        }
        work->fade_step = 8;
        work->fade = 0x80;
        work->anchor = anchor;
        work->phase = phase;
    }
    return node;
}
