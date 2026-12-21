#ifndef SHARED_DUNGEON_EFFECT_STATUS_H
#define SHARED_DUNGEON_EFFECT_STATUS_H

#include "common.h"

/* The effect initializer clears this byte through signed-char storage; the
 * staged entity loader also writes it. No larger allocation is claimed. */
extern signed char staged_spawn_count;

/* Halfword state shared by actor action and replacement overlays (0x800DCF5E). */
extern s16 actor_action_reset_value;

/* Body shared by the monster replacement sprites. Once animation ends, the timer counts down the
 * view's return to neutral tint. Flame, Clown and Arachne also count ticks during animation. */
typedef struct MonsterTintTransition {
    /* PAD: Bytes 0x00-0x95, 0x98-0x99, 0x9B keep the body layout. No use after node clearing in source or traces. */
    u8 pad_00[0x96];
    s16 ticks;
    u8 pad_98[2];
    u8 phase;
} MonsterTintTransition;

/* Source words retained by screen and travel effects until their attack runs. */
extern void *linked_effect_chain_attack_event[];
extern void *warp_attack_event;

#endif
