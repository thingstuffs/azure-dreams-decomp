#ifndef DUNGEON_PLAYER_STATE_H
#define DUNGEON_PLAYER_STATE_H

/* Prototypes of the functions defined in src/dungeon/player/state/. */
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_item_entries.h"
void create_familiar_deployment_effect_with_owner_state(ActorRecord *owner_body, ObjectPosition *source_pos,
                                                        SpriteFrameState *source_sprite);
void enter_idle_timeout_pose(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor);

void clear_item_slot(DungeonItemEntry *item);
struct DroppedObjectMotionBody;
s32 resolve_item_attack(DungeonItemEntry *item, struct DroppedObjectMotionBody *thrown);

extern u8 player_idle_timeout_direction_frames[];

#endif
