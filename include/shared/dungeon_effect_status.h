#ifndef SHARED_DUNGEON_EFFECT_STATUS_H
#define SHARED_DUNGEON_EFFECT_STATUS_H

#include "common.h"

/* Cleared when a monster's replacement sprite is created; the loader sets it, and the sprite then removes itself. */
extern signed char monster_replacement_complete;

/* Halfword state shared by actor action and replacement overlays (0x800DCF5E). */
extern s16 entity_load_phase;

/* Body shared by the monster replacement sprites. Once animation ends, the timer counts down the
 * view's return to neutral tint. Flame, Clown and Arachne also count ticks during animation. */
typedef struct MonsterTintTransition {
    /* PAD: Bytes 0x00-0x95, 0x98-0x99, 0x9B keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x96];
    s16 ticks;
    u8 pad_98[2];
    u8 phase;
} MonsterTintTransition;

/* The linked effect and warp spell each save their caster to use when the attack lands. */
struct ActorRecord;
extern struct ActorRecord *linked_effect_chain_caster[];
extern struct ActorRecord *warp_spell_caster;

#endif
