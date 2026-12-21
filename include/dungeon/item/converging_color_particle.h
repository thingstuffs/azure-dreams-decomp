#ifndef DUNGEON_ITEM_CONVERGING_COLOR_PARTICLE_H
#define DUNGEON_ITEM_CONVERGING_COLOR_PARTICLE_H
#include "shared/sprite_part_command.h"

#include "common.h"
#include "shared/entity.h"

/* The attached tint effect forwards the same owner to each converging particle.
 * Its flags select red, blue and green. The child also keeps the owner's halfword. */
typedef struct S_807AFC9C_4 {
    u8 pad_00[0x14];
    s32 channel_flags;
    u8 pad_18[0x12];
    u16 owner_halfword;
} ParticleColorSource;

/* Body shared by create_converging_color_particle and its installed updater. */
typedef struct ConvergingColorParticleBody {
    ParticleColorSource *channel_source;
    ObjectPosition *target_position;
    u8 pad_08[4];
    s16 steps_left;
} ConvergingColorParticleBody;

/* Sprite source of the converging and reverse-direction particles (stored in SpriteFrameState.source). */
extern SpritePartCommand view_marker_sprite_data[];

#endif
