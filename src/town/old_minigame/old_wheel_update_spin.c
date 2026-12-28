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


/* The wheel of the older casino game: keeps the player on or outside it, turns it and reads the sector under them. */
void old_wheel_update_spin(BettingWheel *wheel, ObjectPosition *position, SpriteFrameState *sprite)
{
    LocalRecord local;
    BettingGame *game;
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

    dx = (town_motion_state.x.v - 0x03600000) >> 16;
    dy = (old_wheel_player_y - 0x03600000) >> 16;
    game = wheel->game;
    old_angle = sprite->angle_z;
    local.rect = old_wheel_light_rect;
    dx_square = dx * dx;
    dy_square = dy * dy;
    distance = func_8006AB90(dx_square + dy_square);
    copied = position->z.v;
    coordinate = &wheel->target.z.v;
    *coordinate = copied;

    if (distance < (old_wheel_player_y > 0x035FFFFF ? 0xB9 : 0xC1)) {
        if (town_motion_state.z.w.i >= position->z.w.i) {
            town_motion_state.x.v = wheel->previous_x;
            old_wheel_player_y = wheel->previous_y;
        }
        coordinate = &wheel->target.x.v;
        *coordinate = town_motion_state.x.v;
        wheel->target.y.v = old_wheel_player_y;
        if (distance < 0x80) {
            wheel->target.z.w.i -= (0x80 - distance) >> 1;
        }

    } else {
        early_far = distance < 0xD1;
        if (early_far) {
            s32 dx_abs;
            s32 dy_abs;

            if (town_motion_state.z.w.i >= position->z.w.i) {
                town_motion_state.x.v = wheel->previous_x;
                old_wheel_player_y = wheel->previous_y;
            }

            dx_abs = abs(dx);
            dy_abs = dy;
            dy_abs = abs(dy_abs);
            if (dx_abs > dy_abs || old_wheel_player_y <= 0x033FFFFF) {
                wheel->target.y.v = old_wheel_player_y;
                if (dx > 0) {
                    wheel->target.x.v = town_motion_state.x.v - 0x00280000;
                } else {
                    wheel->target.x.v = town_motion_state.x.v + 0x00280000;
                }
            } else {
                wheel->target.x.v = town_motion_state.x.v;
                if (dy > 0) {
                    wheel->target.y.v = old_wheel_player_y - 0x00280000;
                } else {
                    wheel->target.y.v = old_wheel_player_y + 0x00280000;
                }
            }
        } else {
            wheel->target.x.v = WORLD_UNITS(0x360);
            wheel->target.y.v = WORLD_UNITS(0x360);
        }

    }

    coordinate = &wheel->previous_x;
    *coordinate = town_motion_state.x.v;
    wheel->previous_y = old_wheel_player_y;

    value = game->bet /
        ((game->selection << 8) + 0x300);
    case_delta = (3 - game->selection) << 5;
    case_x = value + 0x40;
    step = case_delta + case_x;

    switch (wheel->phase) {

    case WHEEL_SPIN_STANDS:
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b += (COLOR_NEUTRAL_LEVEL - sprite->color.c.b) >> 1;
        wheel->target.velocity_z.v = WORLD_UNITS(8);
        break;

    case WHEEL_SPIN_SPEEDS_UP:
        phase_step = wheel->phase_value;
        phase_step += (phase_step + 0x10) >> 4;
        wheel->phase_value = phase_step;
        if (step < wheel->phase_value) {
            wheel->phase_value = step;
            wheel->phase = WHEEL_SPIN_EVEN;
        }
        sprite->angle_z += wheel->phase_value;
        break;

    case WHEEL_SPIN_EVEN:
        angle = sprite->angle_z;
        angle += step;
        sprite->angle_z = angle;
        step_copy = step;
        if (distance >= 0xA1 && old_wheel_player_y > 0x03600000 &&
            game->state == WHEEL_RUN_UP) {
            wheel->phase_value = step_copy;
            wheel->phase = WHEEL_SPIN_PICK_SECTOR;
            break;
        }
        break;

    case WHEEL_SPIN_PICK_SECTOR:
        dx = sprite->angle_z & 0x7FF;
        dy = 0x155;
        if (dx >= 0x6AB) {
            game->result = 0;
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
            game->result = (distance & 1) ? 1 : 2;
        }
        game->timer = 0;
    /* fallthrough */
    case WHEEL_SPIN_SLOWS_DOWN:
        dx = game->selection == 2 ? 6 : 5;
        value = wheel->phase_value;
        value -= value >> dx;
        wheel->phase_value = value;
        sprite->angle_z += value;
        game->timer += wheel->phase_value;
        if (wheel->phase_value < (1 << dx)) {
            wheel->stop_ticks = 0;
            wheel->phase = WHEEL_SPIN_RUNS_OUT;
            break;
        }
        break;

    case WHEEL_SPIN_RUNS_OUT:
        sprite->angle_z += wheel->phase_value;
        game->timer += wheel->phase_value;
        wheel->stop_ticks++;
        if ((wheel->stop_ticks & 3) == 0) {
            wheel->phase_value -= 2;
        }
        if (wheel->phase_value < 4) {
            wheel->phase = WHEEL_SPIN_STANDS;
            break;
        }
        break;

    case WHEEL_SPIN_WON_BEGIN:
        wheel->phase = WHEEL_SPIN_WON_LIGHTS;
        wheel->phase_value = 0;
    /* fallthrough */
    case WHEEL_SPIN_WON_LIGHTS:
        for (dx = 0; dx < 3; dx++) {
            local.rect.x = 0x7A + dx * 0x10;
            local.rect.w = 6;
            x = (wheel->phase_value >> 1) + dx;
            LoadImage_8006E854(&local.rect, collection_center_image_cycle_tiles_alias + ((x % 3) << 5));
        }
        if (wheel->phase_value++ >= 0xC6) {
            wheel->phase = WHEEL_SPIN_STANDS;
        }
    }

    sprite->angle_z &= ANGLE_MASK;
    if ((old_angle >> 8) !=
        (sprite->angle_z >> 8)) {
        SD_Call_80058F88(0x701);
    }
}
