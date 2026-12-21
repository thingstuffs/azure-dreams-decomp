#ifndef DUNGEON_EFFECT_EMISSION_DATA_H
#define DUNGEON_EFFECT_EMISSION_DATA_H

#include "common.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "dungeon/effect/shade.h"

/* The head-bank emitters allocate these children with func_7003CF18(0x212); the body is the
 * FadingMotionParticleBody the SLUS emitters spawn (include/dungeon/effect/shade.h).
 * These constructors address every body member relative to the header.
 * A separate body cursor adds a register and a 0x20 adjustment. */
typedef struct EmitterParticleNode {
    ObjectNodeHeader header;
    FadingMotionParticleBody body;
} EmitterParticleNode;

/* The timed emitters select the vertical offset of a spawned particle
 * with this byte of their source. */
typedef struct EmitterHeightSource {
    u8 pad_00[0x13];
    u8 height_index;
} EmitterHeightSource;

extern SpritePartTexture alternating_tick_effect_sprite_command;
extern SpritePartTexture odd_tick_emitter_sprite_command;
extern SpritePartTexture scattered_emitter_sprite_command;
extern SpritePartTexture periodic_source_effect_sprite_command;

/* The emitters update the first halfword at 0x80094422. No extent beyond that slot is known. */
extern u16 emitted_effect_counter[];

/* Byte lookup by emitter kind at 0x800E0F20; allocation extent is unconfirmed. */
extern u8 emitter_height_offsets[];

#endif
