#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "slus/imports.h"
#include "dungeon/monster/barong.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"

/* Update motion with collision checks, grow the sprite, and flag expired objects. */
void update_motion_and_grow_sprite(BarongGrowingSpriteBody *motion, ObjectPosition *position_arg, SpriteFrameState *sprite)
{
    ObjectPosition *position = position_arg;
    s32 height;
    u16 frame_count;
    u16 scale_x;
    u16 scale_y;
    u16 life_ticks;

    position->x.v += motion->velocity_x;
    motion->velocity_x += motion->acceleration_x;
    if (((s16)sample_terrain_surface_height((u16)position->x.w.i, (u16)position->y.w.i,
                       position->z.w.i) < 0x200) &&
        ((s16)check_left_tile_and_center_height((u16)position->x.w.i, (u16)position->y.w.i,
                            position->z.w.i) != 0)) {
        position->x.v -= motion->velocity_x;
        motion->velocity_x = 0;
        motion->acceleration_x = 0;
    }

    position->y.v += motion->velocity_y;
    motion->velocity_y += motion->acceleration_y;
    if (((s16)sample_terrain_surface_height((u16)position->x.w.i, (u16)position->y.w.i,
                       position->z.w.i) < 0x200) &&
        ((s16)check_left_tile_and_center_height((u16)position->x.w.i, (u16)position->y.w.i,
                            position->z.w.i) != 0)) {
        position->y.v -= motion->velocity_y;
        motion->velocity_y = 0;
        motion->acceleration_y = 0;
    }

    position->z.v += motion->velocity_z;
    motion->velocity_z += motion->acceleration_z;
    height = position->z.w.i;
    if ((s16)sample_terrain_surface_height((u16)position->x.w.i, (u16)position->y.w.i,
                      (u16)position->z.w.i - 4) - 0x10 < height) {
        motion->velocity_z = 0;
        position->z.w.i =
            (s16)sample_terrain_surface_height((u16)position->x.w.i, (u16)position->y.w.i,
                          (u16)position->z.w.i - 4) - 0x11;
        position->z.w.frac = 0;
        if (motion->landed == 0) {
            motion->landed = 1;
            motion->life_ticks = 0;
        }
    }

    frame_count = motion->frame_count + 1;
    motion->frame_count = frame_count;
    if ((frame_count & 3) == 0) {
        advance_sprite_animation_and_textures(sprite);
    }

    scale_x = sprite->scale_x + 0x64;
    sprite->scale_x = scale_x;
    if (scale_x > 0x1000) {
        sprite->scale_x = 0x1000;
    }

    scale_y = sprite->scale_y + 0x64;
    sprite->scale_y = scale_y;
    if (scale_y > 0x1000) {
        sprite->scale_y = 0x1000;
    }

    life_ticks = motion->life_ticks - 1;
    motion->life_ticks = life_ticks;
    if ((s16)life_ticks <= 0) {
        NODE_HEADER(motion)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }

    if (sprite->flags & 0x8000) {
        NODE_HEADER(motion)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
