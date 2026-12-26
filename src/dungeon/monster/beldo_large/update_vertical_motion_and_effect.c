#include "shared/monster_ids.h"
#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/object_flags.h"
#include "sdk/libgte.h"
#include "dungeon/actor/effect.h"
#include "shared/item_ids.h"
#include "dungeon/level/movement_limits.h"



/* Updates vertical animation and triggers an effect upon reaching the resting height. */
void update_vertical_motion_and_effect(LinkedObjectPositionBody *motion, ObjectPosition *position, SpriteFrameState *sprite) {
    DungeonItemEntry effect_args;
    s16 world_y;
    s16 world_x;
    s32 phase;
    s8 tile_y;
    s32 height_offset;
    s32 centered_y;
    u16 frame;
    s16 elapsed;

    switch (motion->phase) {
    case 0:
        frame = motion->elapsed_frames++;
        phase = (u32)frame << 0x10;
        phase >>= 4;
        motion->height_offset = (0 - rsin(phase / 80)) << 7;
        height_offset = motion->height_offset - 0x200000;
        position->z.v = position->velocity_z.v + height_offset;

        return;
    case 1:
        frame = motion->elapsed_frames++;
        phase = (u32)frame << 0x10;
        phase >>= 4;
        motion->height_offset = (0 - rsin(phase / 80)) << 7;
        height_offset = motion->height_offset - 0x200000;
        position->z.v = position->velocity_z.v + height_offset;

        elapsed = motion->elapsed_frames++;
        if (elapsed < 0x14) {
            return;
        }

        motion->elapsed_frames = 0; motion->phase++;
        return;
    case 2:
        position->z.v += WORLD_UNITS(2);
        if (position->z.v < position->velocity_z.v) {
            return;
        }

        position->z.v = position->velocity_z.v;
        effect_args.kind = ITEM_KIND_EGG;
        effect_args.subtype = MONSTER_HIKEWNE;
        effect_args.amount = 0x32;
        effect_args.flags = 0;

        world_x = position->x.w.i;
        if (world_x - TILE_SIZE / 2 >= 0) {
            motion->tile_x = (world_x - TILE_SIZE / 2) >> TILE_SHIFT;
        } else {
            motion->tile_x = (world_x + 0x1F) >> TILE_SHIFT;
        }

        world_y = position->y.w.i;
        centered_y = world_y - TILE_SIZE / 2;
        if (centered_y < 0) {
            centered_y = world_y + 0x1F;
        }
        tile_y = centered_y >> TILE_SHIFT;
        motion->tile_y = tile_y;
        place_item_at_valid_floor_position(motion->tile_x, tile_y,
            position->z.w.i, sprite->source, &effect_args);

        NODE_MARK_REMOVE(motion);
    }
}
