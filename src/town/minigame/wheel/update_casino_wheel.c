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
void update_casino_wheel(BettingWheel *wheel, ObjectPosition *position, LitMeshSprite *sprite) {
    s32 scaled_speed;
    s32 base_speed;
    ObjectPosition *world_pos = &view_reference_entity;
    ObjectPosition *close_pos;
    s32 dx_angle_shift_or_index = (world_pos->x.v + (s32)0xFCA00000) >> 16;
    s32 dy_or_sector_step = (world_pos->y.v + (s32)0xFCA00000) >> 16;
    BettingGame *game;
    s32 prev_angle;
    RECT upload_rect;
    s32 distance_or_sector;
    s32 dx_squared;
    s32 dy_squared;
    s32 abs_dx;
    s32 abs_dy;
    s32 speed_limit;
    s32 sector_start;
    s32 icon_frame;
    s32 z_offset;
    s32 shade;
    s32 is_odd_sector;
    s32 wrapped_angle;

    game = wheel->game;
    prev_angle = (u16)sprite->rotation[2];
    upload_rect = *spin_phase_icon_upload_rect;
    dx_squared = dx_angle_shift_or_index * dx_angle_shift_or_index;
    dy_squared = dy_or_sector_step * dy_or_sector_step;
    distance_or_sector = SquareRoot0(dx_squared + dy_squared);
    wheel->target.z.v = position->z.v;

    if (world_pos->y.v > 0x035FFFFF ? distance_or_sector < 185 : distance_or_sector < 193) {
        close_pos = &view_reference_entity;
        if (close_pos->z.w.i >= position->z.w.i) {
            close_pos->x.v = wheel->previous_x;
            close_pos->y.v = wheel->previous_y;
        }
        wheel->target.x.v = close_pos->x.v;
        wheel->target.y.v = close_pos->y.v;
        if (distance_or_sector < 128) {
            z_offset = (128 - distance_or_sector) >> 1;
            wheel->target.z.w.i -= z_offset;
        }
    } else if (distance_or_sector < 209) {
        ObjectPosition *mid_pos;
        mid_pos = &view_reference_entity;
        if (mid_pos->z.w.i >= position->z.w.i) {
            mid_pos->x.v = wheel->previous_x;
            mid_pos->y.v = wheel->previous_y;
        }

        abs_dx = dx_angle_shift_or_index;
        abs_dx = abs(abs_dx);
        abs_dy = dy_or_sector_step;
        abs_dy = abs(abs_dy);
        if (abs_dx > abs_dy || mid_pos->y.v <= 0x033FFFFF) {
            wheel->target.y.v = mid_pos->y.v;
            if (dx_angle_shift_or_index > 0) {
                wheel->target.x.v = mid_pos->x.v - 0x00280000;
            } else {
                wheel->target.x.v = mid_pos->x.v + 0x00280000;
            }
        } else {
            wheel->target.x.v = mid_pos->x.v;
            if (dy_or_sector_step > 0) {
                wheel->target.y.v = mid_pos->y.v - 0x00280000;
            } else {
                wheel->target.y.v = mid_pos->y.v + 0x00280000;
            }
        }
    } else {
        wheel->target.x.v = WORLD_UNITS(864);
        wheel->target.y.v = WORLD_UNITS(864);
    }

    wheel->previous_x = view_reference_entity.x.v;
    wheel->previous_y = view_reference_entity.y.v;

    scaled_speed = game->bet / ((game->selection << 8) + 0x300);
    base_speed = scaled_speed + 0x40;
    speed_limit = ((3 - game->selection) << 5) + base_speed;

    switch (wheel->phase) {

    case WHEEL_SPIN_STANDS:
        shade = sprite->color.c.b;
        shade += (COLOR_NEUTRAL_LEVEL - shade) >> 1;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = shade;
        wheel->target.velocity_z.v = WORLD_UNITS(8);
        break;

    case WHEEL_SPIN_SPEEDS_UP:
        wheel->spin_speed_or_light_tick += (wheel->spin_speed_or_light_tick + 16) >> 4;
        if (wheel->spin_speed_or_light_tick > speed_limit) {
            wheel->spin_speed_or_light_tick = speed_limit;
            wheel->phase = WHEEL_SPIN_EVEN;
        }
        sprite->rotation[2] += wheel->spin_speed_or_light_tick;
        break;

    case WHEEL_SPIN_EVEN:
        sprite->rotation[2] += speed_limit;
        if (distance_or_sector >= 161 && view_reference_entity.y.v > WORLD_UNITS(864) && game->state == WHEEL_RUN_UP) {
            wheel->spin_speed_or_light_tick = speed_limit;
            wheel->phase = WHEEL_SPIN_PICK_SECTOR;
        }
        break;

    case WHEEL_SPIN_PICK_SECTOR:
        dx_angle_shift_or_index = sprite->rotation[2] & ANGLE_HALF_TURN_MASK;
        if (dx_angle_shift_or_index >= 0x6AB) {
            game->result = WHEEL_FIELD_SIXFOLD;
        } else {
            dy_or_sector_step = 0x155;
            distance_or_sector = 4;
            sector_start = 0x554;
            for (; distance_or_sector >= 0; distance_or_sector--, sector_start -= dy_or_sector_step) {
                if (dx_angle_shift_or_index >= sector_start) {
                    break;
                }
            }
            is_odd_sector = distance_or_sector & 1;
            if (is_odd_sector) {
                game->result = WHEEL_FIELD_THREEFOLD;
            } else {
                game->result = WHEEL_FIELD_TWOFOLD;
            }
        }
        game->timer = 0;

    /* fallthrough */
    case WHEEL_SPIN_SLOWS_DOWN:
        if (game->selection == WHEEL_FIELD_TWOFOLD) {
            dx_angle_shift_or_index = 6;
        } else {
            dx_angle_shift_or_index = 5;
        }
        wheel->spin_speed_or_light_tick -= wheel->spin_speed_or_light_tick >> dx_angle_shift_or_index;
        sprite->rotation[2] += wheel->spin_speed_or_light_tick;
        game->timer += wheel->spin_speed_or_light_tick;
        if (wheel->spin_speed_or_light_tick < (1 << dx_angle_shift_or_index)) {
            wheel->stop_ticks = 0;
            wheel->phase = WHEEL_SPIN_RUNS_OUT;
        }
        break;

    case WHEEL_SPIN_RUNS_OUT:
        sprite->rotation[2] += wheel->spin_speed_or_light_tick;
        game->timer += wheel->spin_speed_or_light_tick;
        wheel->stop_ticks++;
        if ((wheel->stop_ticks & 3) == 0) {
            wheel->spin_speed_or_light_tick -= 2;
        }
        if (wheel->spin_speed_or_light_tick < 4) {
            wheel->phase = WHEEL_SPIN_STANDS;
        }
        break;

    case WHEEL_SPIN_WON_BEGIN:
        wheel->phase = WHEEL_SPIN_WON_LIGHTS;
        wheel->spin_speed_or_light_tick = 0;

    /* fallthrough */
    case WHEEL_SPIN_WON_LIGHTS:
        for (dx_angle_shift_or_index = 0; dx_angle_shift_or_index < 3; dx_angle_shift_or_index++) {
            upload_rect.x = 122 + dx_angle_shift_or_index * 16;
            upload_rect.w = 6;
            icon_frame = (wheel->spin_speed_or_light_tick >> 1) + dx_angle_shift_or_index;
            LoadImage(&upload_rect, spin_phase_icon_pixel_frames[icon_frame % WHEEL_ICON_FRAME_COUNT]);
        }
        if (wheel->spin_speed_or_light_tick++ >= 198) {
            wheel->phase = WHEEL_SPIN_STANDS;
        }
    }

    wrapped_angle = sprite->rotation[2] & ANGLE_MASK;
    sprite->rotation[2] = wrapped_angle;
    if ((prev_angle >> 8) != (wrapped_angle >> 8)) {
        SD_Call(AUDIO_WHEEL_TICK);
    }
}
