#ifndef DUNGEON_EFFECT_EMISSION_DATA_H
#define DUNGEON_EFFECT_EMISSION_DATA_H

#include "common.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/particle.h"

/* The head-bank emitters allocate these children with func_7003CF18(0x212); the body is the
 * FadingMotionParticleBody the SLUS emitters spawn (include/dungeon/effect/shade.h).
 * These constructors address every body member relative to the header.
 * A separate body cursor adds a register and a 0x20 adjustment. */
typedef struct EmitterParticleNode {
    ObjectNodeHeader header;
    FadingMotionParticleBody body;
} EmitterParticleNode;

/* The node that the colored-effect creators make: the emitter's body behind the header. */
typedef struct TimedEmitterNode {
    ObjectNodeHeader header;
    TimedParticleEmitter body;
} TimedEmitterNode;

extern SpritePartTexture alternating_tick_effect_sprite_command;
extern SpritePartTexture odd_tick_emitter_sprite_command;
extern SpritePartTexture scattered_emitter_sprite_command;
extern SpritePartTexture periodic_source_effect_sprite_command;

/* The emitters update the first halfword at 0x80094422. No extent beyond that slot is known. */
extern s16 active_particle_emitter_count[];

/* Height above the ground by species at 0x800E0F20, as in entity_height_offsets; allocation extent is unconfirmed. */
extern u8 emitter_height_offsets[];

#endif
