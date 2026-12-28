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


/* The wheel of fortune: keeps the player on or outside it, turns it, reads the sector, and plays its sound and lights. */
void update_casino_wheel(BettingWheel *wheel, ObjectPosition *position, LitMeshSprite *sprite)
{
    s32 scaled_speed;
    s32 base_speed;
    ObjectPosition *world_pos = &view_reference_entity;
    ObjectPosition *close_pos;
    s32 dx = (world_pos->x.v + (s32)0xFCA00000) >> 16;
    s32 dy = (world_pos->y.v + (s32)0xFCA00000) >> 16;
    BettingGame *game;
    s32 prev_angle;
    RECT point;
    s32 distance;
    s32 dx_squared;
    s32 dy_squared;
    s32 abs_dx;
    s32 abs_dy;
    s32 speed_limit;
    s32 sector_start;
    s32 icon_frame;
    s32 value_close;
    s32 value_idle;
    s32 value_sector;
    s32 value_wrap;

    game = wheel->game;
    prev_angle = (u16)sprite->rotation[2];
    point = *spin_phase_icon_upload_rect;
    dx_squared = dx * dx;
    dy_squared = dy * dy;
    distance = SquareRoot0(dx_squared + dy_squared);
    wheel->target.z.v = position->z.v;

    if (world_pos->y.v > 0x035FFFFF ? distance < 185 : distance < 193) {
        close_pos = &view_reference_entity;
        if (close_pos->z.w.i >= position->z.w.i) {
            close_pos->x.v = wheel->previous_x;
            close_pos->y.v = wheel->previous_y;
        }
        wheel->target.x.v = close_pos->x.v;
        wheel->target.y.v = close_pos->y.v;
        if (distance < 128) {
            value_close = (128 - distance) >> 1;
            wheel->target.z.w.i -= value_close;
        }
    } else if (distance < 209) {
        ObjectPosition *mid_pos;
        mid_pos = &view_reference_entity;
        if (mid_pos->z.w.i >= position->z.w.i) {
            mid_pos->x.v = wheel->previous_x;
            mid_pos->y.v = wheel->previous_y;
        }

        abs_dx = dx;
        abs_dx = abs(abs_dx);
        abs_dy = dy;
        abs_dy = abs(abs_dy);
        if (abs_dx > abs_dy || mid_pos->y.v <= 0x033FFFFF) {
            wheel->target.y.v = mid_pos->y.v;
            if (dx > 0) {
                wheel->target.x.v = mid_pos->x.v - 0x00280000;
            } else {
                wheel->target.x.v = mid_pos->x.v + 0x00280000;
            }
        } else {
            wheel->target.x.v = mid_pos->x.v;
            if (dy > 0) {
                wheel->target.y.v = mid_pos->y.v - 0x00280000;
            } else {
                wheel->target.y.v = mid_pos->y.v + 0x00280000;
            }
        }
    } else {
        wheel->target.x.v = WORLD_UNITS(0x360);
        wheel->target.y.v = WORLD_UNITS(0x360);
    }

    wheel->previous_x = view_reference_entity.x.v;
    wheel->previous_y = view_reference_entity.y.v;

    scaled_speed = game->bet / ((game->selection << 8) + 0x300);
    base_speed = scaled_speed + 0x40;
    speed_limit = ((3 - game->selection) << 5) + base_speed;

    switch (wheel->phase) {

    case WHEEL_SPIN_STANDS:
        value_idle = sprite->color.c.b;
        value_idle += (COLOR_NEUTRAL_LEVEL - value_idle) >> 1;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = value_idle;
        wheel->target.velocity_z.v = WORLD_UNITS(8);
        break;

    case WHEEL_SPIN_SPEEDS_UP:
        wheel->phase_value += (wheel->phase_value + 16) >> 4;
        if (wheel->phase_value > speed_limit) {
            wheel->phase_value = speed_limit;
            wheel->phase = WHEEL_SPIN_EVEN;
        }
        sprite->rotation[2] += wheel->phase_value;
        break;

    case WHEEL_SPIN_EVEN:
        sprite->rotation[2] += speed_limit;
        if (distance >= 161 && view_reference_entity.y.v > WORLD_UNITS(0x360) && game->state == WHEEL_RUN_UP) {
            wheel->phase_value = speed_limit;
            wheel->phase = WHEEL_SPIN_PICK_SECTOR;
        }
        break;

    case WHEEL_SPIN_PICK_SECTOR:
        dx = sprite->rotation[2] & 0x7FF;
        if (dx >= 0x6AB) {
            game->result = 0;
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
                game->result = 1;
            } else {
                game->result = 2;
            }
        }
        game->timer = 0;

    /* fallthrough */
    case WHEEL_SPIN_SLOWS_DOWN:
        if (game->selection == 2) {
            dx = 6;
        } else {
            dx = 5;
        }
        wheel->phase_value -= wheel->phase_value >> dx;
        sprite->rotation[2] += wheel->phase_value;
        game->timer += wheel->phase_value;
        if (wheel->phase_value < (1 << dx)) {
            wheel->stop_ticks = 0;
            wheel->phase = WHEEL_SPIN_RUNS_OUT;
        }
        break;

    case WHEEL_SPIN_RUNS_OUT:
        sprite->rotation[2] += wheel->phase_value;
        game->timer += wheel->phase_value;
        wheel->stop_ticks++;
        if ((wheel->stop_ticks & 3) == 0) {
            wheel->phase_value -= 2;
        }
        if (wheel->phase_value < 4) {
            wheel->phase = WHEEL_SPIN_STANDS;
        }
        break;

    case WHEEL_SPIN_WON_BEGIN:
        wheel->phase = WHEEL_SPIN_WON_LIGHTS;
        wheel->phase_value = 0;

    /* fallthrough */
    case WHEEL_SPIN_WON_LIGHTS:
        for (dx = 0; dx < 3; dx++) {
            point.x = 122 + dx * 16;
            point.w = 6;
            icon_frame = (wheel->phase_value >> 1) + dx;
            LoadImage(&point, spin_phase_icon_pixel_frames[icon_frame % 3]);
        }
        if (wheel->phase_value++ >= 198) {
            wheel->phase = WHEEL_SPIN_STANDS;
        }

    }

    value_wrap = sprite->rotation[2] & ANGLE_MASK;
    sprite->rotation[2] = value_wrap;
    if ((prev_angle >> 8) != (value_wrap >> 8)) {
        SD_Call(0x701);
    }
}
