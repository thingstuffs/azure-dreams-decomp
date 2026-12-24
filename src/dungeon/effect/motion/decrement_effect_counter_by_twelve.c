#include "engine/node/registration.h"
#include "shared/entity.h"
/* Jittered shaded particle creation and countdown-based removal. */
#include "shared/object_node.h"
#include "dungeon/effect/motion/decrement_effect_counter_by_twelve.h"
#include "shared/object_flags.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/sprite.h"


/*
 * Sets pulsing_bolt_effect_updated, subtracts twelve from the signed 16-bit counter at offset 0x32, and flags
 * removal at zero or below.
 */
void decrement_effect_counter_by_twelve(JitteredCountdownParticleBody *body)
{
    pulsing_bolt_effect_updated = 1;
    body->brightness -= 12;
    if (body->brightness <= 0) {
        NODE_MARK_REMOVE(body);
    }
}

static inline s16 jitter_by_sixteen(s32 origin, s16 offset, s32 sample) {
    s16 position = origin + sample;
    s16 shift = offset - 0x10;

    return position + shift;
}

/* Creates a shaded particle at a jittered source offset and stores the supplied countdown and
   rendering values. */
void create_jittered_countdown_effect(
    ObjectNodeHeader *parent, s16 direction, u32 color, s16 brightness,
    s16 x_offset, s16 y_offset, s16 z_offset)
{
    ObjectNodeHeader *object;
    JitteredCountdownParticleBody *state;

    object = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (object != NULL) {
        s32 x_jitter;
        s32 y_jitter;
        s32 z_jitter;
        s32 x_pos;
        s32 y_pos;
        s32 z_pos;
        ObjectPosition *x_dest;
        ObjectPosition *y_dest;
        ObjectPosition *z_dest;

        object->update_callback = decrement_effect_counter_by_twelve;

        x_jitter = rand() & 0x1F;
        x_pos = (u16)parent->position->x.w.i;
        x_dest = object->position;
        x_dest->x.w.i = jitter_by_sixteen(x_pos, x_offset, x_jitter);
        y_jitter = rand() & 0x1F;
        y_pos = (u16)parent->position->y.w.i;
        y_dest = object->position;
        y_dest->y.w.i = jitter_by_sixteen(y_pos, y_offset, y_jitter);

        state = NODE_BODY(object);
        z_jitter = rand() & 0x1F;
        z_pos = (u16)parent->position->z.w.i;
        z_dest = object->position;
        z_dest->z.w.i = jitter_by_sixteen(z_pos, z_offset, z_jitter);
        state->direction = direction;
        state->brightness = brightness;
        register_node(object, draw_linked_shaded_tiles);
        state->rise_step = -0x2000;
        state->color.word = color;
    }
}

