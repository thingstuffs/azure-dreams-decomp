#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "sdk/libgte.h"
#include "dungeon/effect/sprite.h"
#include "slus.h"
#include "dungeon/effect/sprite/create_coordinate_sprite_effect.h"

struct Dst;
struct Elem;


/* Moves a sprite out in a spiral that turns faster and faster, and drops a spark once every eight updates. */
void update_expanding_spiral_motion(ExpandingSpiralBody *motion, ObjectPosition *position, SpriteFrameState *sprite)
{
    s16 next_angle;
    u16 cycle_tick;
    s16 next_tick;
    GameWork *angle_table;

    motion->owner->child_updates++;
    angle_table = &g_game_work;
    cycle_tick = motion->cycle_tick;
    next_tick = cycle_tick + 1;
    motion->cycle_tick = next_tick;
    if (next_tick >= 8) {
        motion->cycle_tick = cycle_tick - 7;
    }
    if (motion->cycle_tick == motion->cycle_index) {
        create_random_offset_sprite_effect(motion->owner, position);
    }
    if (motion->angle_step < 0xC1) {
        motion->angle_step += 8;
    }
    next_angle = motion->angle + motion->angle_step;
    motion->angle = next_angle;
    motion->angle = next_angle % ANGLE_FULL_TURN;
    motion->radius += 4;
    position->x.w.i =
        motion->center_x +
              (((rsin(motion->angle) >> 4) *
                     motion->radius) >> 8);
    position->y.w.i =
        motion->center_y +
              (((rcos(motion->angle) >> 4) *
                     motion->radius) >> 8);
    sprite->angle_z =
        (0 - ((rcos(motion->angle -
                                        angle_table->view.camera_rotation.parts.viewAngle) >> 4) << 8)) >> 8;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(sprite, ribbon_sprite_entries, 0);
    }
}
