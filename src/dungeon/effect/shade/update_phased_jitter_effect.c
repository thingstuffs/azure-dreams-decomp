#include "common.h"
#include "shared/object_flags.h"
#include "sdk/libc.h"
#include "dungeon/effect/shade.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "dungeon/effect/shade_callbacks_api.h"

enum {
    JITTER_WRAP_PICK_VELOCITY = 0,
    JITTER_MID_HOLD_LAST = 1,
    JITTER_MID_HOLD_FIRST = 2,
    JITTER_MID_STOP = 3,
    JITTER_MID_PICK_VELOCITY = 4,
    JITTER_WRAP_HOLD_LAST = 5,
    JITTER_WRAP_HOLD_FIRST = 6,
    JITTER_WRAP_STOP = 7
};



/* Updates effect motion and color, then marks it inactive when its lifetime expires. */
void update_phased_jitter_effect(FadingMotionParticleBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 y_speed;
    u32 phase;

    phase = effect->remaining_ticks & 7;
    switch (phase) {
    case JITTER_MID_HOLD_LAST:
    case JITTER_MID_HOLD_FIRST:
    case JITTER_WRAP_HOLD_LAST:
    case JITTER_WRAP_HOLD_FIRST:
        break;
    case JITTER_WRAP_PICK_VELOCITY:
    case JITTER_MID_PICK_VELOCITY:
        motion->velocity_x.v = (((rand() & 0x3FFF) - 0x2000) << 5);
        y_speed = ((rand() & 0x3FFF) - 0x2000) << 5;
        motion->velocity_y.v = y_speed;
        break;
    case JITTER_MID_STOP:
    case JITTER_WRAP_STOP:
        motion->velocity_x.v = motion->velocity_y.v = 0;
        break;
    }
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    sprite->color.c.r = effect->color.c.r * effect->remaining_ticks / effect->initial_ticks;
    sprite->color.c.g = effect->color.c.g * effect->remaining_ticks / effect->initial_ticks;
    sprite->color.c.b = effect->color.c.b * effect->remaining_ticks / effect->initial_ticks;
    effect->remaining_ticks--;
    if (effect->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
