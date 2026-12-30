#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "dungeon/monster/ghosh.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "sdk/libc.h"

#include "dungeon/data.h"

/* Creates a parent-linked trail particle with mode-specific callbacks and jitter ranges, copying the
 * supplied state values. */
void spawn_jittered_trail_particle(ObjectNodeHeader *parent, s32 color, s16 fade_steps, s16 mode_in)
{
    ObjectNodeHeader *object;
    SpriteFrameState *sprite;
    void *call_object;
    s32 (*draw_callback)(void *, ObjectPosition *, SpriteFrameState *);
    DampedFadeBody *fade;
    s32 shifted_mode;
    void (*update_callback)(DampedFadeBody *, ObjectPosition *);
    s32 mode_index;
    s16 steps;
    s16 mode_value;
    ObjectPosition *position;
    s32 jitter;
    s32 coord;

    mode_value = mode_in;
    steps = fade_steps;
    object = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (object == 0) {
        return;
    }

    shifted_mode = mode_value << 16;
    mode_index = shifted_mode >> 16;
    if (mode_index == GHOSH_TRAIL_DRIFT) {
        update_callback = tick_scaled_rgb_fade;
    } else {
        if (mode_index == GHOSH_TRAIL_FALL) {
            update_callback = advance_ghosh_trail_fade;
        } else {
            update_callback = update_rising_trail_rgb_fade;
        }
    }
    object->update_callback = update_callback;
    object->position->x.w.i =
        parent->position->x.w.i;
    object->position->y.w.i =
        parent->position->y.w.i;
    object->position->z.w.i =
        parent->position->z.w.i;

    if (mode_value == GHOSH_TRAIL_DRIFT) {
        jitter = rand();
        position = object->position;
        coord = (u16) position->x.w.i;
        coord += (jitter & 7) - 4;
        position->x.w.i = coord;
        jitter = rand();
        position = object->position;
        coord = (u16) position->y.w.i;
        coord += (jitter & 7) - 4;
        position->y.w.i = coord;
    } else {
        jitter = rand();
        position = object->position;
        coord = (u16) position->x.w.i;
        coord += (jitter & 0xF) - 0xC;
        position->x.w.i = coord;
        jitter = rand();
        position = object->position;
        coord = (u16) position->y.w.i;
        coord += (jitter & 0xF) - 0xC;
        position->y.w.i = coord;
    }

    call_object = object;
    draw_callback = ghosh_object_callback_2;
    sprite = object->sprite;
    fade = NODE_BODY(object);
    sprite->depth_bias = 0;
    fade->remaining = steps;
    fade->total = steps;
    register_node(call_object, draw_callback);
    fade->base_color.word = color;
    fade->color = color;
}
