#ifndef DUNGEON_PLAYER_OBJECT_EXPERIENCE_H
#define DUNGEON_PLAYER_OBJECT_EXPERIENCE_H

#include "common.h"
#include "shared/entity.h"

void accumulate_experience_award(ActorRecord *actor, u16 amount);
s16 can_entity_gain_level(struct ActorRecord *entity);
void distribute_experience_and_report_gains(ActorRecord *entity);
s32 lower_entity_level(ActorRecord *body, s32 notify_level_loss);
s32 raise_entity_level(ActorRecord *actor, s32 notify_level_gain);
s32 distribute_experience_awards(ActorRecord *defeated_actor);

/* The notify_level_gain argument to raise_entity_level controls level notifications. */
enum LevelUpMessage {
    LEVEL_UP_NO_MESSAGE = 0, /* Apply the gain without the routine's popup or level message */
    LEVEL_UP_SHOW_MESSAGE = 1, /* Show the level popup and format the level gain message */
};

#endif
