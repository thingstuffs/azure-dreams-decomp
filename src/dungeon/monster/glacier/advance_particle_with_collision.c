#include "shared/sprite_frame_state.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/glacier/advance_particle_with_collision.h"
#include "slus.h"
#include "dungeon/monster/glacier.h"


/* Advance motion, resolve collisions, and flag expired movement. */
void advance_particle_with_collision(DirectionalEffectBody *motion, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 height;

    motion->remaining_ticks--;
    advance_sprite_animation_and_textures(sprite);
    position->x.v += motion->velocity_x;
    motion->velocity_x += motion->acceleration_x;
    if (check_left_tile_and_center_height(position->x.w.i, position->y.w.i,
        position->z.w.i) != 0) {
        position->x.v -= motion->velocity_x;
        motion->velocity_x = 0;
        motion->acceleration_x = 0;
    }
    position->y.v += motion->velocity_y;
    motion->velocity_y += motion->acceleration_y;
    if (check_left_tile_and_center_height(position->x.w.i, position->y.w.i,
        position->z.w.i) != 0) {
        position->y.v -= motion->velocity_y;
        motion->velocity_y = 0;
        motion->acceleration_y = 0;
    }
    position->z.v += motion->velocity_z;
    motion->velocity_z += motion->acceleration_z;
    height = position->z.w.i;
    if ((sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                       (u16)position->z.w.i - 4) - 0x10) < height) {
        motion->velocity_x = motion->velocity_y = motion->velocity_z = 0;
        position->z.w.i = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                               (u16)position->z.w.i - 4) - 0x11;
        position->z.w.frac = 0;
        motion->remaining_ticks = 0;
    }
    if (motion->remaining_ticks <= 0) {
        (NODE_HEADER(motion)->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
