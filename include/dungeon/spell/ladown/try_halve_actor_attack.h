#ifndef DUNGEON_SPELL_LADOWN_TRY_HALVE_ACTOR_ATTACK_H
#define DUNGEON_SPELL_LADOWN_TRY_HALVE_ACTOR_ATTACK_H
#include "common.h"
#include "dungeon/effect.h"

/* A fire hit, unless it is reflected: draw a number below the target's luck (0 without luck); when it is under level *
 * 32, or level is 255, and current attack is at least 2, halve current attack and show the loss, otherwise show a
 * miss. */
#include "dungeon/item/message/buffer.h"
#include "dungeon/item.h"
#include "dungeon/effect/screen.h"
#include "shared/entity.h"
#include "dungeon/system/random.h"
extern u8 attack_halved_message[38];
extern u8 attack_halve_failed_message[26];
void halve_actor_attack_unless_reflected(ActorRecord *target, s32 level, ActorRecord *source);
#endif
