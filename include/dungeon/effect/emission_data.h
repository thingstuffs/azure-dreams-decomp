#ifndef DUNGEON_EFFECT_EMISSION_DATA_H
#define DUNGEON_EFFECT_EMISSION_DATA_H

#include "common.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"

/* The head-bank emitters allocate these children with func_7003CF18(0x212).
 * The two halfwords at +0x3E and +0x40 start equal. The update routines
 * that consume them are external to this image. */
typedef struct EmitterParticleNode {
    ObjectNodeHeader header;
    u8 pad_20[0x1E];
    s16 unk_3E;
    s16 unk_40;
    u8 pad_42[6];
    s16 angle;
    s16 radius;
    u8 pad_4C[0xC];
    u16 origin_x;
    u16 origin_y;
    u8 pad_5C[4];
    u16 origin_z;
    SpritePartTexture command;
} EmitterParticleNode;

extern SpritePartTexture alternating_tick_effect_sprite_command;
extern SpritePartTexture odd_tick_emitter_sprite_command;
extern SpritePartTexture scattered_emitter_sprite_command;
extern SpritePartTexture periodic_source_effect_sprite_command;

/* The emitters update the first halfword at 0x80094422. No extent beyond that slot is known. */
extern u16 emitted_effect_counter[];

/* Byte lookup by emitter kind at 0x800E0F20; allocation extent is unconfirmed. */
extern u8 emitter_height_offsets[];

#endif
