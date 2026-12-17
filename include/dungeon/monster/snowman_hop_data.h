#ifndef DUNGEON_MONSTER_SNOWMAN_HOP_DATA_H
#define DUNGEON_MONSTER_SNOWMAN_HOP_DATA_H

#include "common.h"

extern u8 snowman_slot_b_hop_direction_frames[];
extern u8 snowman_slot_b_landing_direction_frames[];
extern u8 snowman_slot_c_hop_direction_frames[];
extern u8 snowman_slot_c_landing_direction_frames[];
extern u8 snowman_slot_f_hop_direction_frames[];
extern u8 snowman_slot_f_landing_direction_frames[];

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

void finish_snowman_tile_hop(struct ActorRecord *body, struct ObjectPosition *motion,
                             struct SpriteFrameState *sprite, struct ActorRecord *actor);

void D_801597F4(struct ActorRecord *body, struct ObjectPosition *position,
                struct SpriteFrameState *sprite, struct ActorRecord *actor);

void D_8016B7F4(struct ActorRecord *body, struct ObjectPosition *position,
                struct SpriteFrameState *sprite, struct ActorRecord *actor);

void D_801537F4(struct ActorRecord *body, struct ObjectPosition *position,
                struct SpriteFrameState *sprite, struct ActorRecord *actor);

#endif
