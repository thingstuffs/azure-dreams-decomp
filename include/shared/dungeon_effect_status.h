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

/* MonsterTintTransition.phase controls the replacement sprite and view tint. */
enum MonsterTintPhase {
    MONSTER_TINT_PLAY_OVERLAY = 0, /* Play the replacement sprite until its animation ends or it goes off screen */
    MONSTER_TINT_RESTORE = 1, /* Ease the view back to neutral and remove the transition when its ticks run out */
};

/* The linked effect and warp spell each save their caster to use when the attack lands. */
struct ActorRecord;
extern struct ActorRecord *linked_effect_chain_caster[];
extern struct ActorRecord *warp_spell_caster;

/* Values of entity_load_phase. */
enum EntityLoadPhase {
    /* The loader looks for a free or reusable slot and starts loading the replacement when possible */
    ENTITY_LOAD_BEGIN = 0,
    ENTITY_LOAD_WAIT_FOR_READ = 1, /* Wait for the CD callback, then prepare or upload the sprites before spawning */
    ENTITY_LOAD_REPLACE = 2, /* Spawn and register the replacement, transfer the actor data and retire the old node */
};

/* The effects of a replaced monster by element. */
enum ReplacementElementEffect {
    /* An actor with no element gets a random choice of the three replacement effects */
    REPLACEMENT_EFFECT_RANDOM = -1,
    REPLACEMENT_EFFECT_FIRE = 0, /* Slot zero supplies the fire replacement effect and can also come up at random */
    REPLACEMENT_EFFECT_WIND = 1, /* Slot one supplies the wind replacement effect and can also come up at random */
    REPLACEMENT_EFFECT_WATER = 2, /* Slot two supplies the water replacement effect and can also come up at random */
    REPLACEMENT_EFFECT_COUNT = 3, /* Choose among three replacement sprites when the actor has no element */
};

#endif
