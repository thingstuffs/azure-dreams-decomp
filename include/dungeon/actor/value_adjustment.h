#ifndef DUNGEON_OVL_191E87C_H
#define DUNGEON_OVL_191E87C_H
#include "common.h"
#include "dungeon/effect.h"




/* Roll the target's 0x3 resistance against the attack level: on a hit, halve its 0x26 counter and run effect 0x53 with that amount, otherwise apply the miss record and run 0x53 with -1. */
#include "dungeon/item/message/buffer.h"
#include "dungeon/item.h"
#include "dungeon/effect/screen.h"
#include "shared/entity.h"
#include "dungeon/system/random.h"
extern u8 attack_halved_message[38];
extern u8 attack_halve_failed_message[26];
void apply_random_actor_value_adjustment(ActorRecord *target, s32 level, ActorRecord *source);
#endif
