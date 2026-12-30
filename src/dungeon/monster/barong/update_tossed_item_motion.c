#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/actor/effect.h"
#include "dungeon/monster/barong.h"
#include "dungeon/level/movement_limits.h"

/* Values of TossedItemMotionBody.phase. */
enum BarongTossPhase {
    /* The tossed item flies in an arc until it reaches the ground and checks for a landing spot */
    BARONG_TOSS_FLY = 0,
    /* Move to the chosen tile center and height, place the replacement item and remove the sprite */
    BARONG_TOSS_SETTLE = 1,
    /* If no tile can hold the item, bounce it upward and shrink it until it hits the floor and disappears */
    BARONG_TOSS_SHRINK_AND_FALL = 2,
};

/* Moves an item through terrain checks, settles it using four saved item bytes, or shrinks its falling
 * sprite. */
void update_tossed_item_motion(TossedItemMotionBody *motion, ObjectPosition *position, SpriteFrameState *sprite) {
    DungeonItemEntry item;
    s32 move_frames;
    s32 fall_height;
    s32 flight_height;
    s32 dx;
    s32 dy;
    s32 cell_y;
    s16 frames_left;
    u16 fall_probe_z;
    u16 flight_probe_z;
    u32 tile_distance;
    SignedPair16 *direction;
    SignedPair16 *directions;
    s32 target_cell_y;

settle:
    if (motion->phase == BARONG_TOSS_SETTLE) {
        if (motion->settle_started == 0) {
            motion->settle_started++;
            cell_y = motion->cell_y;
            dx = position->velocity_x.w.i - motion->cell_x;
            target_cell_y = position->velocity_y.w.i;
            if (dx < 0) {
                dx = -dx;
            }
            dy = target_cell_y - cell_y;
            if (dy < 0) {
                dy = -dy;
            }
            tile_distance = dx + dy;
            switch (tile_distance) {
            case 0:
                move_frames = 4;
                break;
            case 1:
                move_frames = 8;
                break;
            case 2:
                move_frames = 12;
                break;
            case 3:
                move_frames = 14;
                break;
            case 4:
            default:
                move_frames = 16;
                break;
            }
            motion->settle_frames = move_frames;
        }
        frames_left = --motion->settle_frames;
        if (frames_left != 0) {
            position->x.w.i += distance_to_tile_center(position->velocity_x.w.i, position->x.w.i) / frames_left;
            position->y.w.i +=
                distance_to_tile_center(position->velocity_y.w.i, position->y.w.i) / motion->settle_frames;
            position->z.w.i += (position->velocity_z.w.i - position->z.w.i) / motion->settle_frames;
        }
        if (motion->settle_frames <= 0) {
            item.subtype = motion->item.subtype;
            item.kind = motion->item.kind;
            item.amount = motion->item.amount;
            item.flags = motion->item.flags;
            place_item_at_valid_floor_position(position->velocity_x.w.i, position->velocity_y.w.i,
                                               position->velocity_z.w.i, sprite->source, &item);
            NODE_MARK_REMOVE(motion);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            goto settle;
        }
    }
fall:
    if (motion->phase == BARONG_TOSS_SHRINK_AND_FALL) {
        s32 fall_cell_x;
        s32 fall_cell_y;

        position->z.v += motion->velocity_z;
        motion->velocity_z += motion->acceleration_z;
        sprite->scale_x = sprite->scale_y = (sprite->scale_y - 0xC8);
        fall_cell_x = motion->cell_x;
        fall_cell_y = motion->cell_y;
        fall_probe_z = position->z.w.i;
        fall_height = position->z.w.i;
        if ((sample_terrain_surface_height(tile_origin(fall_cell_x), tile_origin(fall_cell_y),
                                           fall_probe_z - HEIGHT_STEP) -
             7) < fall_height) {
            position->z.w.i = sample_terrain_surface_height(tile_origin(motion->cell_x), tile_origin(motion->cell_y),
                                                            position->z.w.i - HEIGHT_STEP);
            position->z.w.frac = 0;
            NODE_MARK_REMOVE(motion);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            goto fall;
        }
    }

    do {
        s32 velocity_y;
        s32 accel_y;

        if (motion->phase != BARONG_TOSS_FLY) {
            return;
        }
        position->x.v += motion->velocity_x;
        motion->velocity_x += motion->acceleration_x;
        position->y.v += motion->velocity_y;
        velocity_y = motion->velocity_y;
        accel_y = motion->acceleration_y;
        velocity_y += accel_y;
        directions = barong_direction_vectors;
        motion->velocity_y = velocity_y;
        direction = &directions[motion->direction];
        if ((motion->cell_x + direction->x) == (position->x.w.i / TILE_SIZE)) {
            if ((motion->cell_y + direction->y) == (position->y.w.i / TILE_SIZE)) {
                if ((is_position_blocked_or_without_floor(position->x.w.i, position->y.w.i,
                                                          position->z.w.i) != 0) ||
                    sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                  position->z.w.i) >= TERRAIN_NO_FLOOR) {
                    position->x.v -= motion->velocity_x;
                    motion->velocity_x = 0;
                    motion->acceleration_x = 0;
                    position->y.v -= motion->velocity_y;
                    motion->velocity_y = 0;
                    motion->acceleration_y = 0;
                } else {
                    motion->cell_x += directions[motion->direction].x;
                    motion->cell_y += directions[motion->direction].y;
                }
                sprite->depth_bias = 0;
            }
        }
        position->z.v += motion->velocity_z;
        motion->velocity_z += motion->acceleration_z;
        flight_probe_z = position->z.w.i;
        flight_height = position->z.w.i;
        if ((sample_terrain_surface_height(tile_origin(motion->cell_x), tile_origin(motion->cell_y),
                                           flight_probe_z - HEIGHT_STEP) -
             16) < flight_height) {
            position->z.w.i = sample_terrain_surface_height(tile_origin(motion->cell_x), tile_origin(motion->cell_y),
                                                            position->z.w.i - HEIGHT_STEP);
            position->z.w.frac = 0;
            motion->acceleration_y = 0;
            motion->velocity_y = 0;
            motion->acceleration_x = 0;
            motion->velocity_x = 0;
            motion->phase++;
            if (find_valid_floor_item_position(motion->cell_x, motion->cell_y,
                                               position->z.w.i - HEIGHT_STEP,
                                               &position->velocity_x.w.i,
                                               &position->velocity_y.w.i,
                                               &position->velocity_z.w.i) == 0) {
                motion->phase = BARONG_TOSS_SHRINK_AND_FALL;
                motion->velocity_z = -0x80000;
            }
        }
    } while (sprite->flags & SPRITE_OFFSCREEN);
}
