#ifndef DUNGEON_EFFECT_PARTICLE_BRIGHTENING_FADE_H
#define DUNGEON_EFFECT_PARTICLE_BRIGHTENING_FADE_H

#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/sprite_part_command.h"

/* Body allocated by create_brightening_fading_effect and updated by
 * update_brightening_fading_effect. The source node supplies its position and sprite. */
typedef struct BrighteningFadeBody {
    /* PAD: Bytes 0x00-0x0B, 0x10-0x3F, 0x46-0x47 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x0C];
    struct ObjectNodeHeader *source_node;
    u8 pad_10[0x30];
    SVECTOR attachment;
    u16 phase;
    s16 initialized;
} BrighteningFadeBody;

/* A tile fragment carries its texture part and the ticks left in which it fades out. */
typedef struct BallisticTileFragmentBody {
    /* PAD: Bytes 0x0C-0x4B keep the body layout. Nothing uses them after the node is cleared. */
    SpritePartTexture part;
    u8 pad_0C[0x40];
    s16 ticks_left;
} BallisticTileFragmentBody;

struct ObjectPosition;
struct SpriteFrameState;
s32 draw_chained_tile_fragments(BallisticTileFragmentBody *payload, struct ObjectPosition *position,
                                struct SpriteFrameState *sprite);

extern u8 terrain_effect_height_steps[][8];

/* Cleared when the tile grid spell begins. No load of it is known in any program of the disc. */
extern s32 mt_burn_value_cleared_at_begin;

/* Texture command of the brightening terrain quads; update_mt_burn_spell sets its U and V from frame_counter each
 * frame. */
extern SpritePartTexture bright_terrain_sprite_part;

#endif
