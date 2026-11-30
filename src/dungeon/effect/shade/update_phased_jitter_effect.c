#include "common.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "sdk/libc.h"
#include "dungeon/effect/shade.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"

typedef struct S_800D50FC_3 {
    u8 pad_00[0x14A0];
    s32 unk_14A0;
} S_800D50FC_3;   /* page in update_phased_jitter_effect */



/* Updates effect motion and color, then marks it inactive when its lifetime expires. */
void update_phased_jitter_effect(FadingMotionParticleBody *effect, ObjectPosition *motion, SpriteFrameState *color) {
    s32 y_speed;
    u16 life_left;
    u32 phase;

    phase = (u16)effect->remaining_ticks & 7;
    switch (phase) {
    case 1:
    case 2:
    case 5:
    case 6:
        break;
    case 0:
    case 4:
        motion->velocity_x.v = (((rand() & 0x3FFF) - 0x2000) << 5);
        y_speed = (s32) (((rand() & 0x3FFF) - 0x2000) << 5);
        motion->velocity_y.v = y_speed;
        break;
    case 3:
    case 7:
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        break;
    }
    motion->x.v = (s32) (motion->x.v + motion->velocity_x.v);
    motion->y.v = (s32) (motion->y.v + motion->velocity_y.v);
    motion->z.v = (s32) (motion->z.v + motion->velocity_z.v);
    color->color.c.r = (s8) ((s32) (effect->color.c.r * effect->remaining_ticks) / effect->initial_ticks);
    color->color.c.g = (s8) ((s32) (effect->color.c.g * effect->remaining_ticks) / effect->initial_ticks);
    color->color.c.b = (s8) ((s32) (effect->color.c.b * effect->remaining_ticks) / effect->initial_ticks);
    life_left = (u16)effect->remaining_ticks - 1;
    effect->remaining_ticks = life_left;
    if ((life_left << 0x10) <= 0) {
        u32 page;

        page = 0x80080000;
        NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | 0x8000);
        ((S_800D50FC_3 *)page)->unk_14A0 = ((S_800D50FC_3 *)page)->unk_14A0 | 0x8000;
    }
}
