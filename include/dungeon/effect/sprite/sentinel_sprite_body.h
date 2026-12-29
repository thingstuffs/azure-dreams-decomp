#ifndef DUNGEON_EFFECT_SPRITE_SENTINEL_SPRITE_BODY_H
#define DUNGEON_EFFECT_SPRITE_SENTINEL_SPRITE_BODY_H
#include "common.h"

/* Body of a sprite effect node whose update removes the node once its removal sentinel is 0xFF: the creators
 * copy their actor's facing into it and clear the sentinel, and set the sentinel to 0xFF when the effect ends. */
typedef struct SentinelSpriteEffectBody {
    /* PAD: Bytes 0x00-0x29, 0x2C-0x9A keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x2A];
    s16 facing;
    u8 pad_2C[0x6F];
    u8 removal_sentinel;
} SentinelSpriteEffectBody;

/* SentinelSpriteEffectBody.removal_sentinel controls the life of the child sprite. */
enum SentinelSpriteState {
    SENTINEL_SPRITE_ACTIVE = 0, /* Keep advancing the child sprite */
    SENTINEL_SPRITE_REMOVE = 0xFF, /* Remove the child sprite on its next update */
};

#endif
