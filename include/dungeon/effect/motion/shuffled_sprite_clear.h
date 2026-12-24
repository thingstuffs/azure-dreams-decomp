#ifndef DUNGEON_EFFECT_MOTION_SHUFFLED_SPRITE_CLEAR_H
#define DUNGEON_EFFECT_MOTION_SHUFFLED_SPRITE_CLEAR_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_part_command.h"

/* Body of a child effect that clears captured sprite columns in shuffled order. */
typedef struct ShuffledSpriteClearBody {
    s16 state;
    s16 timer;
    u8 pad_04[0x6];
    u16 unk_0A;
    u16 unk_0C;
    u8 pad_0E[0x12];
    SpritePartTexture part;
    ActorRecord *owner;
    ActorRecord *target;
    struct RisingCaptureSpell *parent;
} ShuffledSpriteClearBody;

extern SpritePartTexture rising_capture_child_source;

#endif
