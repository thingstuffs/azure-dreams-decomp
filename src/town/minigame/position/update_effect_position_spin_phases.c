#include "common.h"
#include "shared/entity.h"
#include "shared/entity_objects.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "town/minigame/position.h"
#include "town/minigame/effect.h"
#include "shared/direction.h"
#include "town/scene/animation.h"


/* Update the effect position, spin phases, animated icons, and rotation sound. */
void update_effect_position_spin_phases(SpinPhaseWork *state_arg, ObjectPosition *position, LitMeshSprite *effect_arg)
{
    s32 scaled_speed;
    s32 base_speed;
    ObjectPosition *world_pos = &view_reference_entity;
    ObjectPosition *close_pos;
    s32 dx = (world_pos->x.v + (s32)0xFCA00000) >> 16;
    s32 dy = (world_pos->y.v + (s32)0xFCA00000) >> 16;
    TownEffect *display;
    s32 prev_angle;
    RECT point;
    s32 distance;
    s32 dx_squared;
    s32 dy_squared;
    s32 abs_dx;
    s32 abs_dy;
    s32 speed_limit;
    s32 sector_start;
    s32 reduced_speed;
    s32 icon_frame;
    s32 value_close;
    s32 value_idle;
    s16 value_accel;
    s32 value_sector;
    s32 value_decel;
    s16 value_draw;
    s32 value_wrap;

    display = state_arg->owner;
    prev_angle = (u16)effect_arg->rotation[2];
    point = *spin_phase_icon_upload_rect;
    dx_squared = dx * dx;
    dy_squared = dy * dy;
    distance = SquareRoot0(dx_squared + dy_squared);
    state_arg->target.z.v = position->z.v;

    if (world_pos->y.v > 0x035FFFFF ? distance < 185 : distance < 193) {
        close_pos = &view_reference_entity;
        if (close_pos->z.w.i >= position->z.w.i) {
            close_pos->x.v = state_arg->previous_x;
            close_pos->y.v = state_arg->previous_y;
        }
        state_arg->target.x.v = close_pos->x.v;
        state_arg->target.y.v = close_pos->y.v;
        if (distance < 128) {
            value_close = (128 - distance) >> 1;
            state_arg->target.z.w.i -= value_close;
        }
    } else if (distance < 209) {
        ObjectPosition *mid_pos;
        mid_pos = &view_reference_entity;
        if (mid_pos->z.w.i >= position->z.w.i) {
            mid_pos->x.v = state_arg->previous_x;
            mid_pos->y.v = state_arg->previous_y;
        }

        abs_dx = dx;
        abs_dx = abs(abs_dx);
        abs_dy = dy;
        abs_dy = abs(abs_dy);
        if (abs_dx > abs_dy || mid_pos->y.v <= 0x033FFFFF) {
            state_arg->target.y.v = mid_pos->y.v;
            if (dx > 0) {
                state_arg->target.x.v = mid_pos->x.v - 0x00280000;
            } else {
                state_arg->target.x.v = mid_pos->x.v + 0x00280000;
            }
        } else {
            state_arg->target.x.v = mid_pos->x.v;
            if (dy > 0) {
                state_arg->target.y.v = mid_pos->y.v - 0x00280000;
            } else {
                state_arg->target.y.v = mid_pos->y.v + 0x00280000;
            }
        }
    } else {
        state_arg->target.x.v = WORLD_UNITS(0x360);
        state_arg->target.y.v = WORLD_UNITS(0x360);
    }

    state_arg->previous_x = view_reference_entity.x.v;
    state_arg->previous_y = view_reference_entity.y.v;

    scaled_speed = display->amount / ((display->phase << 8) + 0x300);
    base_speed = scaled_speed + 0x40;
    speed_limit = ((3 - display->phase) << 5) + base_speed;

    switch (state_arg->phase) {

    case WHEEL_SPIN_STANDS:
        value_idle = effect_arg->color.c.b;
        value_idle += (COLOR_NEUTRAL_LEVEL - value_idle) >> 1;
        effect_arg->color.c.r = effect_arg->color.c.g = effect_arg->color.c.b = value_idle;
        state_arg->target.velocity_z.v = WORLD_UNITS(8);
        break;

    case WHEEL_SPIN_SPEEDS_UP:
        reduced_speed = ((s16)state_arg->phase_value + 16) >> 4;
        value_accel = state_arg->phase_value + reduced_speed;
        state_arg->phase_value = value_accel;
        if (value_accel > speed_limit) {
            state_arg->phase_value = speed_limit;
            state_arg->phase = WHEEL_SPIN_EVEN;
        }
        effect_arg->rotation[2] += state_arg->phase_value;
        break;

    case WHEEL_SPIN_EVEN:
        effect_arg->rotation[2] += speed_limit;
        if (distance >= 161 && view_reference_entity.y.v > WORLD_UNITS(0x360) && display->state == WHEEL_RUN_UP) {
            state_arg->phase_value = speed_limit;
            state_arg->phase = WHEEL_SPIN_PICK_SECTOR;
        }
        break;

    case WHEEL_SPIN_PICK_SECTOR:
        dx = effect_arg->rotation[2] & 0x7FF;
        if (dx >= 0x6AB) {
            display->phase2 = 0;
        } else {
            dy = 0x155;
            distance = 4;
            sector_start = 0x554;
            for (; distance >= 0; distance--, sector_start -= dy) {
                if (dx >= sector_start) {
                    break;
                }
            }
            value_sector = distance & 1;
            if (value_sector) {
                display->phase2 = 1;
            } else {
                display->phase2 = 2;
            }
        }
        display->timer = 0;

    /* fallthrough */
    case WHEEL_SPIN_SLOWS_DOWN:
        if (display->phase == 2) {
            dx = 6;
        } else {
            dx = 5;
        }
        value_decel = (s16)state_arg->phase_value >> dx;
        reduced_speed = state_arg->phase_value - value_decel;
        state_arg->phase_value = reduced_speed;
        effect_arg->rotation[2] += state_arg->phase_value;
        display->timer += state_arg->phase_value;
        if ((s16)state_arg->phase_value < (1 << dx)) {
            state_arg->stop_ticks = 0;
            state_arg->phase = WHEEL_SPIN_RUNS_OUT;
        }
        break;

    case WHEEL_SPIN_RUNS_OUT:
        effect_arg->rotation[2] += state_arg->phase_value;
        display->timer += state_arg->phase_value;
        state_arg->stop_ticks++;
        if ((state_arg->stop_ticks & 3) == 0) {
            state_arg->phase_value -= 2;
        }
        if ((s16)state_arg->phase_value < 4) {
            state_arg->phase = WHEEL_SPIN_STANDS;
        }
        break;

    case WHEEL_SPIN_WON_BEGIN:
        state_arg->phase = WHEEL_SPIN_WON_LIGHTS;
        state_arg->phase_value = 0;

    /* fallthrough */
    case WHEEL_SPIN_WON_LIGHTS:
        for (dx = 0; dx < 3; dx++) {
            point.x = 122 + dx * 16;
            point.w = 6;
            icon_frame = ((s16)state_arg->phase_value >> 1) + dx;
            LoadImage(&point, spin_phase_icon_pixel_frames[icon_frame % 3]);
        }
        value_draw = state_arg->phase_value++;
        if (value_draw >= 198) {
            state_arg->phase = WHEEL_SPIN_STANDS;
        }

    }

    value_wrap = effect_arg->rotation[2] & ANGLE_MASK;
    effect_arg->rotation[2] = value_wrap;
    if ((prev_angle >> 8) != (value_wrap >> 8)) {
        SD_Call(0x701);
    }
}
