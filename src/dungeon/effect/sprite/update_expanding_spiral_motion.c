#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "records/Rec_D_80082E80.h"
#include "sdk/libgte.h"
#include "dungeon/effect/sprite.h"
#include "slus.h"
#include "dungeon/effect/sprite/create_coordinate_sprite_effect.h"

struct Dst;
struct Elem;


   /* arg0 in update_expanding_spiral_motion */

/* Advance expanding spiral motion and update the moving object. */
void update_expanding_spiral_motion(ExpandingSpiralBody *motion, ObjectPosition *position, SpriteFrameState *object)
{
    s16 next_angle;
    u16 cycle_tick;
    u16 next_tick;
    GameWork *angle_table;
    SpiralEffectController *owner;

    owner = motion->owner;
    owner->active++;
    angle_table = &g_game_work;
    cycle_tick = motion->cycle_tick;
    next_tick = cycle_tick + 1;
    motion->cycle_tick = next_tick;
    if ((s16)next_tick >= 8) {
        motion->cycle_tick = (u16)(cycle_tick - 7);
    }
    if (motion->cycle_tick == motion->cycle_index) {
        create_random_offset_sprite_effect(motion->owner, position);
    }
    if (motion->angle_step < 0xC1) {
        motion->angle_step = (s16)((u16)motion->angle_step + 8);
    }
    next_angle = motion->angle + (u16)motion->angle_step;
    motion->angle = (s16)next_angle;
    motion->angle = (s16)(next_angle % 0x1000);
    motion->radius = (s16)(motion->radius + 4);
    position->x.w.i =
        (s16)(motion->center_x +
              ((s32)((rsin(motion->angle) >> 4) *
                     motion->radius) >> 8));
    position->y.w.i =
        (s16)(motion->center_y +
              ((s32)((rcos(motion->angle) >> 4) *
                     motion->radius) >> 8));
    object->angle_z =
        (s16)((s32)(0 - ((rcos(motion->angle -
                                        angle_table->view.camera_rotation.parts.viewAngle) >> 4) << 8)) >> 8);
    advance_sprite_animation_and_textures(object);
    if (object->flags & 0x6000) {
        select_record_entry_and_value(object, ribbon_sprite_entries, 0);
    }
}
