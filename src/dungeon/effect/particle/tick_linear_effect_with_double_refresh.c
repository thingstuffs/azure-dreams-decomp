#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/particle.h"

typedef struct {
    s32 x;
    s32 y;
    s32 z;
    s32 dx;
    s32 dy;
    s32 dz;
} Position;

#include "slus.h"

/* Advance the position and timer, setting completion flags when the timer expires. */
void tick_linear_effect_with_double_refresh(ShortLivedRedSparkBody *state, ObjectPosition *pos, SpriteFrameState *handle)
{
    s32 dy;
    s32 dz;
    u16 timer;

    dy = pos->velocity_y.v;
    dz = pos->velocity_z.v;
    pos->x.v += pos->velocity_x.v;
    pos->y.v += dy;
    pos->z.v += dz;
    advance_sprite_animation_and_textures(handle);
    advance_sprite_animation_and_textures(handle);
    timer = *(u16 *)((u8 *)state + 0x32) - 1;
    state->ticks_remaining = timer;
    if ((timer << 16) <= 0) {
        *(u16 *)((u8 *)state - 2) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
