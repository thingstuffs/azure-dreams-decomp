#include "shared/monster_ids.h"
#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/object_flags.h"
#include "sdk/libgte.h"
#include "dungeon/actor/effect.h"
#include "shared/item_ids.h"
#include "dungeon/level/movement_limits.h"

enum {
    HIKEWNE_EGG_HOVER = 0,
    HIKEWNE_EGG_PREPARE_DROP = 1,
    HIKEWNE_EGG_DROP = 2
};

/* Bobs the object above its resting height, then lowers it there, tries to place a HiKewne egg on the floor and
 * removes the node. */
void update_hikewne_egg_and_place_on_landing(LinkedObjectPositionBody *motion, ObjectPosition *position,
                                             SpriteFrameState *sprite) {
    DungeonItemEntry egg;
    s16 world_y;
    s16 world_x;
    s32 phase;
    s8 tile_y;
    s32 height_offset;
    s32 centered_y;
    u16 frame;
    s16 elapsed;

    switch (motion->phase) {
    case HIKEWNE_EGG_HOVER:
        frame = motion->bob_counter++;
        phase = (u32)frame << 16;
        phase >>= 4;
        motion->height_offset = (0 - rsin(phase / 80)) << 7;
        height_offset = motion->height_offset - 0x200000;
        position->z.v = position->velocity_z.v + height_offset;

        return;
    case HIKEWNE_EGG_PREPARE_DROP:
        frame = motion->bob_counter++;
        phase = (u32)frame << 16;
        phase >>= 4;
        motion->height_offset = (0 - rsin(phase / 80)) << 7;
        height_offset = motion->height_offset - 0x200000;
        position->z.v = position->velocity_z.v + height_offset;

        elapsed = motion->bob_counter++;
        if (elapsed < 20) {
            return;
        }

        motion->bob_counter = 0;
        motion->phase++;
        return;
    case HIKEWNE_EGG_DROP:
        position->z.v += WORLD_UNITS(2);
        if (position->z.v < position->velocity_z.v) {
            return;
        }

        position->z.v = position->velocity_z.v;
        egg.kind = ITEM_KIND_EGG;
        egg.subtype = MONSTER_HIKEWNE;
        egg.amount = 0x32;
        egg.flags = 0;

        world_x = position->x.w.i;
        if (world_x - TILE_SIZE / 2 >= 0) {
            motion->tile_x = (world_x - TILE_SIZE / 2) >> TILE_SHIFT;
        } else {
            motion->tile_x = (world_x + 31) >> TILE_SHIFT;
        }

        world_y = position->y.w.i;
        centered_y = world_y - TILE_SIZE / 2;
        if (centered_y < 0) {
            centered_y = world_y + 31;
        }
        tile_y = centered_y >> TILE_SHIFT;
        motion->tile_y = tile_y;
        place_item_at_valid_floor_position(motion->tile_x, tile_y,
                                           position->z.w.i, sprite->source, &egg);

        NODE_MARK_REMOVE(motion);
    }
}
