#include "common.h"
#include "shared/game_work.h"
#include "dungeon/player/motion.h"
#include "shared/entity.h"
#include "shared/pad_state.h"

/* Converts directional input to an angle, optionally stepping from the current angle, and updates flags. */
u16 resolve_player_input_facing(s16 direction_offset, s16 *flags, s16 *angle) {
    u32 input = (u16)g_game_work.buttons;
    s32 directions;
    s16 result = -1;

    directions = input & PAD_DIRECTIONS;
    if (!(input & PAD_TRIANGLE)) {
        *flags &= 0xFFF;
    }
    switch (input >> 12) {
    case 2:
        if (!((u16)*flags & directions)) {
            s32 offset = direction_offset;

            result = (0 - offset) << DIRECTION_SHIFT;
        }
        break;
    case 6: {
        s32 offset = direction_offset;

        result = (1 - offset) << DIRECTION_SHIFT;
        *flags = (*flags & 0xFFF) | directions;
        break;
    }
    case 4:
        if (!((u16)*flags & directions)) {
            s32 offset = direction_offset;

            result = (2 - offset) << DIRECTION_SHIFT;
        }
        break;
    case 12: {
        s32 offset = direction_offset;

        result = (3 - offset) << DIRECTION_SHIFT;
        *flags = (*flags & 0xFFF) | directions;
        break;
    }
    case 8:
        if (!((u16)*flags & directions)) {
            s32 offset = direction_offset;

            result = (4 - offset) << DIRECTION_SHIFT;
        }
        break;
    case 9: {
        s32 offset = direction_offset;

        result = (5 - offset) << DIRECTION_SHIFT;
        *flags = (*flags & 0xFFF) | directions;
        break;
    }
    case 1:
        if (!((u16)*flags & directions)) {
            s32 offset = direction_offset;

            result = (6 - offset) << DIRECTION_SHIFT;
        }
        break;
    case 3: {
        s32 offset = direction_offset;

        result = (7 - offset) << DIRECTION_SHIFT;
        *flags = (*flags & 0xFFF) | directions;
        break;
    }
    default:
        *flags &= 0xFFF;
        break;
    }
    *flags &= ~PLAYER_TURNING;
    if (angle != NULL && result != -1) {
        *angle = *angle & 0x800 ? *angle | 0xF800 : *angle & 0x7FF;
        result = result & 0x800 ? result | 0xF800 : result & 0x7FF;
        if (__builtin_abs(*angle - result) > 0x800) {
            result = (*angle & 0xF000) | (result & 0xFFF);
        }
        if (*angle < result) {
            result = *angle + 0x200;
            *flags |= PLAYER_TURNING;
        } else if (result < *angle) {
            result = *angle - 0x200;
            *flags |= PLAYER_TURNING;
        }
    }
    return result & 0xFFF;
}
