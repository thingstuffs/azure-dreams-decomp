#ifndef DUNGEON_MONSTER_KRAKEN_H
#define DUNGEON_MONSTER_KRAKEN_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Body of Kraken's recoil particle: update_kraken_recoil allocates the node, sets the
 * lifetime and installs update_linear_motion_effect, which counts it down and removes the node at zero. */
typedef struct KrakenParticleBody {
    /* PAD: Bytes 0x00-0x47 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x48];
    s16 lifetime;
} KrakenParticleBody;

void update_kraken_charge_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor);

void update_sleeping_kraken(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_kraken_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* Callback entry points. */
void update_kraken_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_kraken_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

void update_kraken_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 kraken_spell_effect_direction_frames[];

extern u8 kraken_charge_windup_direction_frames[];
extern u8 kraken_spell_direction_frames[];

void update_linear_motion_effect(KrakenParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

extern u8 kraken_hop_direction_frames[];

/* Kraken's spell: the ticks before its next phase, and the lifetime of its two effect groups. */
enum {
    KRAKEN_SPELL_RELEASE_TICKS = 6,
    KRAKEN_SPELL_IMAGE_TICKS = 10
};

/* Animation group of Kraken's recoil particles. */
#define KRAKEN_RECOIL_PARTICLE_GROUP 0x2D

/* Animation group of the hidden child sprite in the Kraken sleep action. */
#define KRAKEN_SLEEP_CHILD_GROUP 0x27 /* Select the same clip at creation and whenever the sleeping child reappears */

#endif
