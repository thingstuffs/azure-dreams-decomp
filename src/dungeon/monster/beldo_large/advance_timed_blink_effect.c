#include "dungeon/monster/beldo_large_data.h"
#include "slus.h"
/* The blink updater uses the external dispatch table. */
#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/object_flags.h"
#include "dungeon/system.h"
#include "shared/object_node.h"

/* Advances a timed blinking effect, triggers sounds, and sets completion flags. */
void advance_timed_blink_effect(SecondaryEncounterObjectBody *state_data, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 bright_shade;
    u16 dim_shade;
    u16 frame;

    switch (state_data->phase) {
    case 1:
        frame = ++state_data->frame;
        if (!(frame & 3)) {
            initialize_timed_motion_step(6, 0xC);
            play_sound_if_enabled(AUDIO_VIEW_SHAKE);
        }
        if (!(state_data->frame & 7)) {
            bright_shade = 0xFF;
            if (sprite->color.c.r != bright_shade) {
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b =
                    bright_shade;
            } else {
                dim_shade = COLOR_NEUTRAL_LEVEL;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = dim_shade;
            }
        }
        if (state_data->frame == 0x28) {
            encounter_blink_update_flag = 1;
        }
        if (state_data->frame >= 0x28) {
            state_data->phase++;
            return;
        }
        break;
    case 2:
        state_data->frame++;
        if (!(state_data->frame & 3)) {
            play_sound_if_enabled(AUDIO_VIEW_SHAKE);
        }
        if (!(state_data->frame & 7)) {
            bright_shade = 0xFF;
            if (sprite->color.c.r != bright_shade) {
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b =
                    bright_shade;
            } else {
                dim_shade = COLOR_NEUTRAL_LEVEL;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = dim_shade;
            }
        }
        if (state_data->frame >= 0x3C) {
            state_data->frame = 0;
            state_data->phase++;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            return;
        }
        break;
    case 4:
        NODE_MARK_REMOVE(state_data);
    /* fallthrough */
    case 0:
    case 3:
    default:
        break;
    }
}
