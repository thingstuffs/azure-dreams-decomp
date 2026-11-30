#ifndef DUNGEON_PLAYER_OBJECT_ACTION_STATE_H
#define DUNGEON_PLAYER_OBJECT_ACTION_STATE_H

#include "common.h"
#include "shared/entity.h"

struct EntityRec;

/* Dungeon action blocking predicate. */
s32 is_dungeon_action_blocked(void);
s32 has_pending_dungeon_activity(void *unused_actor);
s32 has_pending_actor_or_turn_action(void *unused_actor);
s32 has_active_actor_or_pending_action(ActorRecord *body);

s16 try_claim_dungeon_action_slot(ActorRecord *actor);
s32 has_low_actor_mp(ActorRecord *record);

extern u8 dungeon_defeat_reward_defeated_lead_message[12];
extern u8 dungeon_defeat_reward_first_exp_tail_message[8];
extern u8 dungeon_defeat_reward_first_obtained_infix_message[13];
extern u8 dungeon_defeat_reward_second_exp_tail_message[8];
extern u8 dungeon_defeat_reward_second_obtained_infix_message[13];
extern u8 dungeon_level_decreased_tail_message[18];
extern u8 dungeon_level_demoted_to_level_infix_message[24];
extern u8 dungeon_level_down_banner_message[15];
extern u8 dungeon_level_increased_tail_message[];
extern u8 dungeon_level_now_level_infix_message[];
extern u8 dungeon_level_stat_decrease_level_infix_message[9];
extern u8 dungeon_level_stat_level_infix_message[];
extern u8 dungeon_level_up_banner_message[];
#endif
