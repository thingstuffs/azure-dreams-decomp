#include "common.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "sdk/libc.h"
#include "town/scene/animation.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/direction.h"

typedef struct {
    RECT rect;
    u8 pad[16];
} LocalRecord;


/* The wheel of the older casino game: keeps the player on or outside it, turns it and reads the result when it stops. */
void old_wheel_update_spin(CollectionCenterControlBody *ctrl, ObjectPosition *position, SpriteFrameState *sprite)
{
    LocalRecord local;
    BettingGame *work;
    s32 dx;
    s32 dy;
    s32 dx_square;
    s32 dy_square;
    s32 distance;
    s32 step;
    s16 step_copy;
    s32 phase_step;
    s32 angle;
    s32 case_x;
    s32 case_delta;
    s32 value;
    s32 limit;
    s32 x;
    s32 old_angle;
    s32 copied;
    s32 *coordinate;
    s32 early_far;
    s16 case5_old;

    dx = (town_motion_state.x.v - 0x03600000) >> 16;
    dy = (collection_target_y - 0x03600000) >> 16;
    work = ctrl->work;
    old_angle = sprite->angle_z;
    local.rect = collection_center_vram_rect_template;
    dx_square = dx * dx;
    dy_square = dy * dy;
    distance = func_8006AB90(dx_square + dy_square);
    copied = position->z.v;
    coordinate = &ctrl->saved_position.z.v;
    *coordinate = copied;

    if (distance < (collection_target_y > 0x035FFFFF ? 0xB9 : 0xC1)) {
        if (town_motion_state.z.w.i >= position->z.w.i) {
            town_motion_state.x.v = ctrl->previous_x;
            collection_target_y = ctrl->previous_y;
        }
        coordinate = &ctrl->saved_position.x.v;
        *coordinate = town_motion_state.x.v;
        ctrl->saved_position.y.v = collection_target_y;
        if (distance < 0x80) {
            ctrl->saved_position.z.w.i -= (0x80 - distance) >> 1;
        }

    } else {
        early_far = distance < 0xD1;
        if (early_far) {
            s32 dx_abs;
            s32 dy_abs;

            if (town_motion_state.z.w.i >= position->z.w.i) {
                town_motion_state.x.v = ctrl->previous_x;
                collection_target_y = ctrl->previous_y;
            }

            dx_abs = abs(dx);
            dy_abs = dy;
            dy_abs = abs(dy_abs);
            if (dx_abs > dy_abs || collection_target_y <= 0x033FFFFF) {
                ctrl->saved_position.y.v = collection_target_y;
                if (dx > 0) {
                    ctrl->saved_position.x.v = town_motion_state.x.v - 0x00280000;
                } else {
                    ctrl->saved_position.x.v = town_motion_state.x.v + 0x00280000;
                }
            } else {
                ctrl->saved_position.x.v = town_motion_state.x.v;
                if (dy > 0) {
                    ctrl->saved_position.y.v = collection_target_y - 0x00280000;
                } else {
                    ctrl->saved_position.y.v = collection_target_y + 0x00280000;
                }
            }
        } else {
            ctrl->saved_position.x.v = WORLD_UNITS(0x360);
            ctrl->saved_position.y.v = WORLD_UNITS(0x360);
        }

    }

    coordinate = &ctrl->previous_x;
    *coordinate = town_motion_state.x.v;
    ctrl->previous_y = collection_target_y;

    value = work->bet /
        ((work->selection << 8) + 0x300);
    case_delta = (3 - work->selection) << 5;
    case_x = value + 0x40;
    step = case_delta + case_x;

    switch (ctrl->phase) {

    case WHEEL_SPIN_STANDS:
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b += (COLOR_NEUTRAL_LEVEL - sprite->color.c.b) >> 1;
        ctrl->saved_position.velocity_z.v = WORLD_UNITS(8);
        break;

    case WHEEL_SPIN_SPEEDS_UP:
        phase_step = (s16)ctrl->phase_value;
        phase_step += (phase_step + 0x10) >> 4;
        ctrl->phase_value = phase_step;
        if (step < (s16)phase_step) {
            ctrl->phase_value = step;
            ctrl->phase = WHEEL_SPIN_EVEN;
        }
        sprite->angle_z += ctrl->phase_value;
        break;

    case WHEEL_SPIN_EVEN:
        angle = sprite->angle_z;
        angle += step;
        sprite->angle_z = angle;
        step_copy = step;
        if (distance >= 0xA1 && collection_target_y > 0x03600000 &&
            work->state == WHEEL_RUN_UP) {
            ctrl->phase_value = step_copy;
            ctrl->phase = WHEEL_SPIN_PICK_SECTOR;
            break;
        }
        break;

    case WHEEL_SPIN_PICK_SECTOR:
        dx = sprite->angle_z & 0x7FF;
        dy = 0x155;
        if (dx >= 0x6AB) {
            work->result = 0;
        } else {
            distance = 4;
            limit = 0x554;
            while (1) {
                if (dx < limit) {
                    distance--;
                    if (distance >= 0) {
                        limit -= dy;
                        continue;
                    }
                }
                break;
            }
            work->result = (distance & 1) ? 1 : 2;
        }
        work->timer = 0;
    /* fallthrough */
    case WHEEL_SPIN_SLOWS_DOWN:
        dx = work->selection == 2 ? 6 : 5;
        value = (s16)ctrl->phase_value;
        value -= value >> dx;
        ctrl->phase_value = value;
        sprite->angle_z += value;
        work->timer += ctrl->phase_value;
        if ((s16)ctrl->phase_value < (1 << dx)) {
            ctrl->stop_ticks = 0;
            ctrl->phase = WHEEL_SPIN_RUNS_OUT;
            break;
        }
        break;

    case WHEEL_SPIN_RUNS_OUT:
        sprite->angle_z += ctrl->phase_value;
        work->timer += ctrl->phase_value;
        ctrl->stop_ticks++;
        if ((ctrl->stop_ticks & 3) == 0) {
            ctrl->phase_value -= 2;
        }
        if ((s16)ctrl->phase_value < 4) {
            ctrl->phase = WHEEL_SPIN_STANDS;
            break;
        }
        break;

    case WHEEL_SPIN_WON_BEGIN:
        ctrl->phase = WHEEL_SPIN_WON_LIGHTS;
        ctrl->phase_value = 0;
    /* fallthrough */
    case WHEEL_SPIN_WON_LIGHTS:
        for (dx = 0; dx < 3; dx++) {
            local.rect.x = 0x7A + dx * 0x10;
            local.rect.w = 6;
            x = ((s16)ctrl->phase_value >> 1) + dx;
            LoadImage_8006E854(&local.rect, collection_center_image_cycle_tiles_alias + ((x % 3) << 5));
        }
        case5_old = ctrl->phase_value;
        ctrl->phase_value = case5_old + 1;
        if (case5_old >= 0xC6) {
            ctrl->phase = WHEEL_SPIN_STANDS;
        }
    }

    sprite->angle_z &= ANGLE_MASK;
    if ((old_angle >> 8) !=
        (sprite->angle_z >> 8)) {
        SD_Call_80058F88(0x701);
    }
}
