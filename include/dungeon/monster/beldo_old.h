#ifndef DUNGEON_MONSTER_BELDO_OLD_H
#define DUNGEON_MONSTER_BELDO_OLD_H

#include "common.h"

extern s16 beldo_turn_angle_steps[];
struct ObjectPosition;
struct SpriteFrameState;
struct AttachedSpriteWithOffsetBody;

void sync_old_beldo_part_to_owner(struct AttachedSpriteWithOffsetBody *root, struct ObjectPosition *output_transform, struct SpriteFrameState *target_part);

extern s8 D_8006BDA8;
extern s8 D_8006BDB8;
extern s32 D_80085990;
#endif
