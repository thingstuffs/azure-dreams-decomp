#ifndef SHARED_FADE_EFFECT_H
#define SHARED_FADE_EFFECT_H

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libgte_matrix.h"

/* Body of the particles that fade from their first color to black in a fixed time. Some slow down as they fly,
 * those of a trail rise or sink steadily; how they move is not kept here. */
typedef struct DampedFadeBody {
    SpriteColor base_color; /* packed at creation, read as RGB by fade callbacks */
    SpriteColor current; /* the faded colour; the fourth byte is not written */
    s32 color; /* what is drawn: first base_color, then current */
    u8 pad0c[0x8];
    u16 angle; /* set by spawn_randomized_directional_effect; no reader identified */
    u8 pad16[0x1c];
    s16 remaining, total; /* updates left, and the brightness as a part of total */
} DampedFadeBody;

/* Body of the sprites that a flying Zu or Kid leaves behind: each follows a turned arc, loops its animation and
 * fades, and goes when its red has faded far enough. */
typedef struct BankEffectFadeBody {
    u8 pad_00[0x4];
    SVECTOR offset; /* point on the arc, before the turn */
    SVECTOR origin; /* place in the world where the arc begins */
    SVECTOR rotation; /* turn of the arc; that of Zu swings while it flies */
    u8 pad_1C[0x2C];
    s16 countdown; /* bends the path of the sprites of Zu; Kid does not use it */
    u8 pad_4A[0x2];
    s16 phase; /* 0: moves and fades, 1: is removed */
} BankEffectFadeBody;

/* Body of the sprites that a launched effect and the warp leave behind. They lose a quarter of their color on each
 * update and go when they are nearly black; that is read from the sprite, not from here. */
typedef struct TrailFadeBody {
    /* PAD: Bytes 0x00-0x2F keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x30];
    s16 initial_value; /* set to 16 at creation; not read */
} TrailFadeBody;

#endif
