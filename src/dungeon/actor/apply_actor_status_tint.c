#include "dungeon/actor/apply_actor_status_tint.h"
#include "dungeon/item.h"
#include "shared/actor_status_flags.h"

/* Fades the colour from neutral grey (0x80) toward the source tint and back over 32 frames. */
void compute_pulsing_tint_offsets(const CVECTOR *src, SpriteColor *color)
{
    s16 red;
    s16 green;
    s16 blue;
    s16 weight = g_game_work.frame_counter;

    weight &= 0x1F;
    if (weight & 0x10) {
        weight = -weight & 0x1F;
        if (weight == 0) {
            weight = 0x10;
        }
    }
    red = (COLOR_NEUTRAL_LEVEL - src->r) * weight / 16;
    green = (COLOR_NEUTRAL_LEVEL - src->g) * weight / 16;
    blue = (COLOR_NEUTRAL_LEVEL - src->b) * weight / 16;
    color->c.r = COLOR_NEUTRAL_LEVEL - red;
    color->c.g = COLOR_NEUTRAL_LEVEL - green;
    color->c.b = COLOR_NEUTRAL_LEVEL - blue;
}

/* Tints the sprite colour for the first active status, unless an effect owns the colour. */
void apply_actor_status_tint(s32 flags, SpriteColor *color) {
    if (!(flags & ACTOR_NO_STATUS_TINT)) {
        const CVECTOR *tint;

        if (flags & ACTOR_MP_EMPTY) {
            tint = &mp_empty_status_tint_color;
        } else if (flags & ACTOR_PARALYZED) {
            tint = &paralyzed_status_tint_color;
        } else if (flags & ACTOR_POISONED) {
            tint = &poisoned_status_tint_color;
        } else if (flags & ACTOR_CONFUSED) {
            tint = &confused_status_tint_color;
        } else if (flags & ACTOR_BLIND) {
            tint = &blind_status_tint_color;
        } else {
            tint = &neutral_status_tint_color;
        }
        if (tint != NULL) {
            compute_pulsing_tint_offsets(tint, color);
        }
    }
}
