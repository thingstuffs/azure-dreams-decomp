#ifndef DUNGEON_PLAYER_OBJECT_EXPERIENCE_H
#define DUNGEON_PLAYER_OBJECT_EXPERIENCE_H

#include "common.h"
#include "shared/entity.h"

void accumulate_experience_award(ActorRecord *actor, u16 amount);
s16 can_entity_gain_level(struct ActorRecord *entity);
void distribute_experience_and_report_gains(ActorRecord *entity);
s32 lower_entity_level(ActorRecord *body, s32 show_message);
s32 raise_entity_level(ActorRecord *actor, s32 show_message);
s32 distribute_experience_awards(ActorRecord *defeated_actor);

#endif
