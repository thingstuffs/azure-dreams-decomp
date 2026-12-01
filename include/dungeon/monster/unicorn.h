#ifndef DUNGEON_MONSTER_UNICORN_H
#define DUNGEON_MONSTER_UNICORN_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"



void update_unicorn_spell_hop(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void *spawn_unicorn(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

/* Frame tables the spawn factory installs: the default set, and the set used
 * when it starts the monster asleep. */
extern u8 unicorn_frame_set[];
extern u8 unicorn_sleep_direction_frames[];
/* Action continuation installed in ActorRecord.unk_8C by the spawn and move handlers. */
extern u8 unicorn_action_continuation_address;

extern u8 D_80170A50[];
extern u8 D_80173F68[];
extern u8 D_801745D8[];
extern u8 D_80174D94[];
extern u8 D_80174DA4[];
extern u8 D_80174E24[];
extern s32 D_80174E2C[];
extern s16 D_80174E38[];
extern void *D_80174E40[];

#endif
