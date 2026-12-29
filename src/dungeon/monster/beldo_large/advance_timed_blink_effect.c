#include "dungeon/monster/beldo_large_data.h"
#include "slus.h"
/* The blink updater uses the external dispatch table. */
#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/object_flags.h"
#include "dungeon/system.h"
#include "shared/object_node.h"

enum {
    BELDO_BLINK_WAIT = 0,
    BELDO_BLINK_SHAKE = 1,
    BELDO_BLINK_WITH_SOUND = 2,
    BELDO_BLINK_HOLD_NEUTRAL = 3,
    BELDO_BLINK_REMOVE = 4
};

/* Advances a timed blinking effect, triggers sounds, and sets completion flags. */
void advance_timed_blink_effect(SecondaryEncounterObjectBody *blink_effect, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 bright_shade;
    u16 dim_shade;
    u16 frame;

    switch (blink_effect->phase) {
    case BELDO_BLINK_SHAKE:
        frame = ++blink_effect->frame;
        if (!(frame & 3)) {
            start_camera_shake(6, 0xC);
            play_sound_if_enabled(AUDIO_VIEW_SHAKE);
        }
        if (!(blink_effect->frame & 7)) {
            bright_shade = 0xFF;
            if (sprite->color.c.r != bright_shade) {
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b =
                    bright_shade;
            } else {
                dim_shade = COLOR_NEUTRAL_LEVEL;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = dim_shade;
            }
        }
        if (blink_effect->frame == 0x28) {
            encounter_blink_update_flag = 1;
        }
        if (blink_effect->frame >= 0x28) {
            blink_effect->phase++;
            return;
        }
        break;
    case BELDO_BLINK_WITH_SOUND:
        blink_effect->frame++;
        if (!(blink_effect->frame & 3)) {
            play_sound_if_enabled(AUDIO_VIEW_SHAKE);
        }
        if (!(blink_effect->frame & 7)) {
            bright_shade = 0xFF;
            if (sprite->color.c.r != bright_shade) {
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b =
                    bright_shade;
            } else {
                dim_shade = COLOR_NEUTRAL_LEVEL;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = dim_shade;
            }
        }
        if (blink_effect->frame >= 0x3C) {
            blink_effect->frame = 0;
            blink_effect->phase++;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            return;
        }
        break;
    case BELDO_BLINK_REMOVE:
        NODE_MARK_REMOVE(blink_effect);
    /* fallthrough */
    case BELDO_BLINK_WAIT:
    case BELDO_BLINK_HOLD_NEUTRAL:
    default:
        break;
    }
}
