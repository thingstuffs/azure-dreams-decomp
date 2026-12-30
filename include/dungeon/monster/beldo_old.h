#ifndef DUNGEON_MONSTER_BELDO_OLD_H
#define DUNGEON_MONSTER_BELDO_OLD_H

#include "common.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_status.h"

extern s16 beldo_turn_angle_steps[];
struct ObjectPosition;
struct SpriteFrameState;
struct AttachedSpriteWithOffsetBody;

void sync_old_beldo_part_to_owner(struct AttachedSpriteWithOffsetBody *attachment,
                                  struct ObjectPosition *output_transform, struct SpriteFrameState *target_part);

extern s16 beldo_old_direction_tile_x_steps[8];
extern s16 beldo_old_direction_tile_y_steps[8];

/* This earlier image imports its own copy of the dungeon status block. */
extern DungeonGlobalStatus beldo_old_dungeon_status;

void *spawn_old_beldo(s16 entity_id, s32 tile_x, s16 tile_y, u16 initial_height);

extern struct ActorRecord *beldo_old_target_actor;
/* The sprite of the actor that the monsters go for, as reference_tile_object is in the released engine. */
extern struct SpriteFrameState beldo_old_reference_tile_object;
extern DungeonRoom beldo_old_dungeon_rooms[];

#endif
