#ifndef DUNGEON_EFFECT_PARTICLE_BRIGHTENING_FADE_H
#define DUNGEON_EFFECT_PARTICLE_BRIGHTENING_FADE_H

#include "common.h"
#include "shared/sprite_part_command.h"

/* Body allocated by create_brightening_fading_effect and updated by
 * update_brightening_fading_effect. The source node supplies its position and sprite. */
typedef struct BrighteningFadeBody {
    u8 pad_00[0x0C];
    struct ObjectNodeHeader *source_node;
    u8 pad_10[0x30];
    u16 offset_x;
    u16 offset_y;
    s16 offset_z;
    u8 pad_46[0x2];
    s16 phase;
    s16 initialized;
} BrighteningFadeBody;


/* A tile fragment carries its texture part and the time left before it fades. */
typedef struct BallisticTileFragmentBody {
    SpritePartTexture part;
    u8 pad_0C[0x40];
    s16 ticks_left;
} BallisticTileFragmentBody;

struct ObjectPosition;
struct SpriteFrameState;
s32 draw_linked_object_chain(BallisticTileFragmentBody *payload, struct ObjectPosition *position,
                            struct SpriteFrameState *sprite);

extern u8 terrain_effect_height_steps[][8];

#endif
