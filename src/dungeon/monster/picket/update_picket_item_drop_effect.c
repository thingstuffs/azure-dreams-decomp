#include "common.h"
#include "dungeon/monster/picket.h"
#include "shared/object_flags.h"
#include "dungeon/actor/effect.h"

/* Updates a timed movement animation and marks its completion. */
void update_picket_item_drop_effect(PicketItemDropBody *drop, ObjectPosition *motion, SpriteFrameState *visual) {
    s32 state;
    s32 z_step;
    s32 speed_or_z;
    s32 current_z;
    s32 next_height;
    u16 timer;
    u16 next_scale;

    state = drop->phase;
    switch (state) {
    case 0:
        if (visual->flags & 0x8000) {
            drop->phase = 2;
            return;
        }
        drop->timer = 12;
        drop->phase = drop->phase + 1;

    case 1:
    {
        s32 target_x;
        s32 current_x;

        target_x = drop->tile_x << 6;
        current_x = motion->x.w.i - 0x20;
        motion->x.w.i = (u16)motion->x.w.i +
            ((target_x - current_x) >> 1);
    }
        z_step = drop->tile_y;
        speed_or_z = motion->velocity_z.v + 0x30000;
        next_height = motion->z.v + speed_or_z;
        motion->velocity_z.v = speed_or_z;
        current_z = motion->y.w.i - 0x20;
        z_step <<= 6;
        motion->z.v = next_height;
        z_step -= current_z;
        z_step >>= 1;
        motion->y.w.i = (u16)motion->y.w.i + z_step;
        if (visual->scale_x < 0x1000U) {
            next_scale = visual->scale_y + 0x50;
            visual->scale_y = next_scale;
            visual->scale_x = next_scale;
        }
        timer = drop->timer - 1;
        drop->timer = timer;
        if ((timer << 16) != 0) {
            return;
        }
        motion->velocity_z.v = 0;
        drop->phase = drop->phase + 1;
        return;

    case 2:
        place_item_at_valid_floor_position(drop->tile_x,
                      drop->tile_y,
                      (s16)(((u16) motion->z.w.i) - 0x20),
                      (s32)visual->source, &drop->drop_item_descriptor);
        NODE_HEADER(drop)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;

        return;
    }
}
