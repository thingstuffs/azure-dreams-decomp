#ifndef DUNGEON_ITEM_CONVERGING_COLOR_PARTICLE_H
#define DUNGEON_ITEM_CONVERGING_COLOR_PARTICLE_H
#include "shared/sprite_part_command.h"

#include "common.h"
#include "shared/entity.h"

/* Body shared by create_converging_color_particle and its installed updater: the attached tint effect hands on its
 * actor, whose property_flags bits 1, 2 and 4 select red, blue and green. */
typedef struct ConvergingColorParticleBody {
    ActorRecord *color_actor;
    ObjectPosition *target_position;
    u8 pad_08[4];
    s16 steps_left;
} ConvergingColorParticleBody;

/* Sprite source of the converging and reverse-direction particles (stored in SpriteFrameState.source). */
extern SpritePartCommand view_marker_sprite_data[];

#endif
