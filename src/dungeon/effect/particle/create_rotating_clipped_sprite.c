#include "shared/object_node.h"
#include "dungeon/effect/particle.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/monster/beldo_large/encounter_position_data.h"

/* Creates an object at an offset position and initializes its selected variant. */
void create_rotating_clipped_sprite(u32 *source_pos, s16 variant) {
    ObjectPosition *buffer;
    SpriteFrameState *child;
    RotatingClippedSpriteBody *state;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(0x212);
    if (object != 0) {
        state = NODE_BODY(object);
        state->ticks_remaining = 0x1E;
        state->unk_1A = 0x1E;
        if ((variant << 0x10) == 0) {
            object->update_callback = tick_rotating_rect_effect;
        } else {
            object->update_callback = update_reverse_rotating_clipped_sprite;
        }
        register_node(object, project_sprite_chain);
        child = object->sprite;
        child->tpage_abr = 0x20;
        child->depth_bias = 0;
        child->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        buffer = object->position;
        buffer->x.v = source_pos[0];
        buffer->y.v = source_pos[1];
        buffer->z.v = source_pos[2] + 0xFF880000;
        child = object->sprite;
        child->scale_y = 0x1000;
        child->scale_x = 0x1000;
        child->color.c.b = 0x80;
        child->color.c.g = 0x80;
        child->color.c.r = 0x80;
        child->flags |= 0x80;
        __builtin_memcpy(&state->part, &encounter_object_position_template, sizeof(state->part));
        child->source = &state->part;
    }
}
