#ifndef DUNGEON_EFFECT_SPRITE_SHADED_EFFECT_UPDATE_FLAG_H
#define DUNGEON_EFFECT_SPRITE_SHADED_EFFECT_UPDATE_FLAG_H

#include "common.h"

/* Shaded effect update flag at 0x80025B60. */
extern s16 shaded_effect_update_flag;

/* shaded_effect_update_flag tells Dark Wave whether its projectile or a child ran. */
enum ShadedPartActivity {
    SHADED_PARTS_IDLE = 0, /* Finish the spell if no part reports activity between checks */
    SHADED_PARTS_UPDATED = 1, /* Parts of the spell still live, so it goes on */
};

#endif
