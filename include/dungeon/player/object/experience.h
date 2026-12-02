#ifndef DUNGEON_PLAYER_OBJECT_EXPERIENCE_H
#define DUNGEON_PLAYER_OBJECT_EXPERIENCE_H

#include "common.h"
#include "shared/entity.h"

void accumulate_experience_award(u8 *record, u16 amount);
s32 can_entity_gain_level(void *entity);
void distribute_experience_and_report_gains(ActorRecord *entity);
s32 lower_entity_level(ActorRecord *body, s32 show_message);
s32 raise_entity_level(ActorRecord *actor, s32 show_message);

#endif
