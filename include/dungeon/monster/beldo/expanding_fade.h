#ifndef DUNGEON_MONSTER_BELDO_EXPANDING_FADE_H
#define DUNGEON_MONSTER_BELDO_EXPANDING_FADE_H

#include "common.h"
#include "shared/dungeon_moving_views.h"

/* create_beldo_expanding_fade initializes this body and installs
 * expand_fade_effect_and_expire, which tracks the source, expands, and fades. */
typedef struct BeldoExpandingFadeBody {
    /* PAD: Bytes 0x00-0x95, 0x98-0xA7, 0xAA-0xAB keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x96];
    s16 ticks_left;
    u8 pad_98[0x10];
    s16 duration;
    u8 pad_AA[2];
    struct ObjectPosition *source_position;
} BeldoExpandingFadeBody;

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

void create_beldo_expanding_fade(struct ActorRecord *unused_body, struct ObjectPosition *source_transform,
                                 struct SpriteFrameState *sprite_template, struct ActorRecord *actor);

void expand_fade_effect_and_expire(BeldoExpandingFadeBody *effect, struct ObjectPosition *position,
                                   struct SpriteFrameState *sprite);

#endif
