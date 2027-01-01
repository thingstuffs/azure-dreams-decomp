#include "common.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "sdk/libc.h"
#include "town/scene/animation.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/direction.h"
#include "town/minigame/position.h"
#include "shared/audio_commands.h"

typedef struct {
    RECT rect;
    u8 pad[16];
} LocalRecord;

/* The wheel of the older casino game: keeps the player on or outside it, turns it and reads the sector under them. */
void old_wheel_update_spin(BettingWheel *wheel, ObjectPosition *position, SpriteFrameState *sprite) {
    LocalRecord light_upload;
    BettingGame *game;
    s32 dx_angle_shift_or_index;
    s32 dy_or_sector_width;
    s32 dx_square;
    s32 dy_square;
    s32 distance_or_sector;
    s32 step;
    s16 step_copy;
    s32 phase_step;
    s32 angle;
    s32 bet_step;
    s32 selection_step;
    s32 bet_term;
    s32 spin_speed;
    s32 limit;
    s32 light_phase;
    s32 old_angle;
    s32 wheel_z;
    s32 *coordinate;
    s32 near_rim;

    dx_angle_shift_or_index = (town_motion_state.x.v - 0x03600000) >> 16;
    dy_or_sector_width = (old_wheel_player_y - 0x03600000) >> 16;
    game = wheel->game;
    old_angle = sprite->angle_z;
    light_upload.rect = old_wheel_light_rect;
    dx_square = dx_angle_shift_or_index * dx_angle_shift_or_index;
    dy_square = dy_or_sector_width * dy_or_sector_width;
    distance_or_sector = old_minigame_SquareRoot0(dx_square + dy_square);
    wheel_z = position->z.v;
    coordinate = &wheel->target.z.v;
    *coordinate = wheel_z;

    if (distance_or_sector < (old_wheel_player_y > 0x035FFFFF ? 0xB9 : 0xC1)) {
        if (town_motion_state.z.w.i >= position->z.w.i) {
            town_motion_state.x.v = wheel->previous_x;
            old_wheel_player_y = wheel->previous_y;
        }
        coordinate = &wheel->target.x.v;
        *coordinate = town_motion_state.x.v;
        wheel->target.y.v = old_wheel_player_y;
        if (distance_or_sector < 0x80) {
            wheel->target.z.w.i -= (0x80 - distance_or_sector) >> 1;
        }

    } else {
        near_rim = distance_or_sector < 0xD1;
        if (near_rim) {
            s32 dx_abs;
            s32 dy_abs;

            if (town_motion_state.z.w.i >= position->z.w.i) {
                town_motion_state.x.v = wheel->previous_x;
                old_wheel_player_y = wheel->previous_y;
            }

            dx_abs = abs(dx_angle_shift_or_index);
            dy_abs = dy_or_sector_width;
            dy_abs = abs(dy_abs);
            if (dx_abs > dy_abs || old_wheel_player_y <= 0x033FFFFF) {
                wheel->target.y.v = old_wheel_player_y;
                if (dx_angle_shift_or_index > 0) {
                    wheel->target.x.v = town_motion_state.x.v - 0x00280000;
                } else {
                    wheel->target.x.v = town_motion_state.x.v + 0x00280000;
                }
            } else {
                wheel->target.x.v = town_motion_state.x.v;
                if (dy_or_sector_width > 0) {
                    wheel->target.y.v = old_wheel_player_y - 0x00280000;
                } else {
                    wheel->target.y.v = old_wheel_player_y + 0x00280000;
                }
            }
        } else {
            wheel->target.x.v = WORLD_UNITS(864);
            wheel->target.y.v = WORLD_UNITS(864);
        }
    }

    coordinate = &wheel->previous_x;
    *coordinate = town_motion_state.x.v;
    wheel->previous_y = old_wheel_player_y;

    bet_term = game->bet /
               ((game->selection << 8) + 0x300);
    selection_step = (3 - game->selection) << 5;
    bet_step = bet_term + 0x40;
    step = selection_step + bet_step;

    switch (wheel->phase) {

    case WHEEL_SPIN_STANDS:
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b += (COLOR_NEUTRAL_LEVEL - sprite->color.c.b) >> 1;
        wheel->target.velocity_z.v = WORLD_UNITS(8);
        break;

    case WHEEL_SPIN_SPEEDS_UP:
        phase_step = wheel->spin_speed_or_light_tick;
        phase_step += (phase_step + 0x10) >> 4;
        wheel->spin_speed_or_light_tick = phase_step;
        if (step < wheel->spin_speed_or_light_tick) {
            wheel->spin_speed_or_light_tick = step;
            wheel->phase = WHEEL_SPIN_EVEN;
        }
        sprite->angle_z += wheel->spin_speed_or_light_tick;
        break;

    case WHEEL_SPIN_EVEN:
        angle = sprite->angle_z;
        angle += step;
        sprite->angle_z = angle;
        step_copy = step;
        if (distance_or_sector >= 0xA1 && old_wheel_player_y > 0x03600000 &&
            game->state == WHEEL_RUN_UP) {
            wheel->spin_speed_or_light_tick = step_copy;
            wheel->phase = WHEEL_SPIN_PICK_SECTOR;
            break;
        }
        break;

    case WHEEL_SPIN_PICK_SECTOR:
        dx_angle_shift_or_index = sprite->angle_z & ANGLE_HALF_TURN_MASK;
        dy_or_sector_width = 0x155;
        if (dx_angle_shift_or_index >= 0x6AB) {
            game->result = WHEEL_FIELD_SIXFOLD;
        } else {
            distance_or_sector = 4;
            limit = 0x554;
            while (1) {
                if (dx_angle_shift_or_index < limit) {
                    distance_or_sector--;
                    if (distance_or_sector >= 0) {
                        limit -= dy_or_sector_width;
                        continue;
                    }
                }
                break;
            }
            game->result = (distance_or_sector & 1) ? WHEEL_FIELD_THREEFOLD : WHEEL_FIELD_TWOFOLD;
        }
        game->timer = 0;
    /* fallthrough */
    case WHEEL_SPIN_SLOWS_DOWN:
        dx_angle_shift_or_index = game->selection == WHEEL_FIELD_TWOFOLD ? 6 : 5;
        spin_speed = wheel->spin_speed_or_light_tick;
        spin_speed -= spin_speed >> dx_angle_shift_or_index;
        wheel->spin_speed_or_light_tick = spin_speed;
        sprite->angle_z += spin_speed;
        game->timer += wheel->spin_speed_or_light_tick;
        if (wheel->spin_speed_or_light_tick < (1 << dx_angle_shift_or_index)) {
            wheel->stop_ticks = 0;
            wheel->phase = WHEEL_SPIN_RUNS_OUT;
            break;
        }
        break;

    case WHEEL_SPIN_RUNS_OUT:
        sprite->angle_z += wheel->spin_speed_or_light_tick;
        game->timer += wheel->spin_speed_or_light_tick;
        wheel->stop_ticks++;
        if ((wheel->stop_ticks & 3) == 0) {
            wheel->spin_speed_or_light_tick -= 2;
        }
        if (wheel->spin_speed_or_light_tick < 4) {
            wheel->phase = WHEEL_SPIN_STANDS;
            break;
        }
        break;

    case WHEEL_SPIN_WON_BEGIN:
        wheel->phase = WHEEL_SPIN_WON_LIGHTS;
        wheel->spin_speed_or_light_tick = 0;
    /* fallthrough */
    case WHEEL_SPIN_WON_LIGHTS:
        for (dx_angle_shift_or_index = 0; dx_angle_shift_or_index < 3; dx_angle_shift_or_index++) {
            light_upload.rect.x = 122 + dx_angle_shift_or_index * 16;
            light_upload.rect.w = 6;
            light_phase = (wheel->spin_speed_or_light_tick >> 1) + dx_angle_shift_or_index;
            old_minigame_LoadImage(&light_upload.rect, collection_center_image_cycle_tiles_alias +
                                                           ((light_phase % WHEEL_ICON_FRAME_COUNT) << 5));
        }
        if (wheel->spin_speed_or_light_tick++ >= 0xC6) {
            wheel->phase = WHEEL_SPIN_STANDS;
        }
    }

    sprite->angle_z &= ANGLE_MASK;
    if ((old_angle >> 8) !=
        (sprite->angle_z >> 8)) {
        old_minigame_SD_Call(AUDIO_WHEEL_TICK);
    }
}
