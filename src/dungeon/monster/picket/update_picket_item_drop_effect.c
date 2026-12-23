#include "common.h"
#include "dungeon/monster/picket.h"
#include "shared/object_flags.h"
#include "dungeon/actor/effect.h"
#include "dungeon/level/movement_limits.h"

/* Updates a timed movement animation and marks its completion. */
void update_picket_item_drop_effect(ActorRecord *drop, ObjectPosition *motion, SpriteFrameState *visual) {
    s32 z_step;
    s32 speed_or_z;
    s32 current_z;
    s32 next_height;
    u16 timer;
    s32 target_x;
    s32 current_x;

    switch (drop->action_phase) {
    case 0:
        if (visual->flags & SPRITE_OFFSCREEN) {
            drop->action_phase = 2;
            return;
        }
        drop->action_timer = 12;
        drop->action_phase++;

    /* fallthrough */
    case 1:
        target_x = drop->tail.scratch.picket_drop.tile_x << 6;
        current_x = motion->x.w.i - TILE_SIZE / 2;
        motion->x.w.i += (target_x - current_x) >> 1;
        z_step = drop->tail.scratch.picket_drop.tile_y;
        speed_or_z = motion->velocity_z.v + 0x30000;
        next_height = motion->z.v + speed_or_z;
        motion->velocity_z.v = speed_or_z;
        current_z = motion->y.w.i - TILE_SIZE / 2;
        z_step <<= 6;
        motion->z.v = next_height;
        z_step -= current_z;
        z_step >>= 1;
        motion->y.w.i += z_step;
        if (visual->scale_x < 0x1000U) {
            visual->scale_x = visual->scale_y = (visual->scale_y + 0x50);
        }
        drop->action_timer--;
        if (drop->action_timer != 0) {
            return;
        }
        motion->velocity_z.v = 0;
        drop->action_phase++;
        return;

    case 2:
        place_item_at_valid_floor_position(drop->tail.scratch.picket_drop.tile_x,
                      drop->tail.scratch.picket_drop.tile_y,
                      motion->z.w.i - 0x20,
                      visual->source, &drop->carried_item);
        NODE_MARK_REMOVE(drop);

        return;
    }
}
