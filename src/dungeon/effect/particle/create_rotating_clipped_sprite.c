#include "shared/object_node.h"
#include "dungeon/effect/particle.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/monster/beldo_large/encounter_position_data.h"

/* Creates an object at an offset position and initializes its selected variant. */
void create_rotating_clipped_sprite(ObjectPosition *source_pos, s16 variant) {
    ObjectPosition *buffer;
    SpriteFrameState *child;
    RotatingClippedSpriteBody *state;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != 0) {
        state = NODE_BODY(object);
        state->ticks_remaining = 0x1E;
        state->unk_1A = 0x1E;
        if (variant == 0) {
            object->update_callback = tick_rotating_rect_effect;
        } else {
            object->update_callback = update_reverse_rotating_clipped_sprite;
        }
        register_node(object, project_sprite_chain);
        child = object->sprite;
        child->tpage_abr = BLEND_ADD;
        child->depth_bias = 0;
        child->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        buffer = object->position;
        buffer->x.v = source_pos->x.v;
        buffer->y.v = source_pos->y.v;
        buffer->z.v = source_pos->z.v - 0x780000;
        child = object->sprite;
        child->scale_x = child->scale_y = ONE;
        child->color.c.r = child->color.c.g = child->color.c.b = COLOR_NEUTRAL_LEVEL;
        child->flags |= SPRITE_HIDDEN;
        __builtin_memcpy(&state->part, &encounter_object_position_template, sizeof(state->part));
        child->source = &state->part;
    }
}
