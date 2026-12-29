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

void update_kraken_charge_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);



void update_sleeping_kraken(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_kraken_recoil(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);

/* Callback entry points. */
void update_kraken_defeat(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void update_actor_callbacks_movement_and_terrain(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite);

void update_actor_animation_and_dispatch(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 kraken_spell_effect_direction_frames[];

extern u8 kraken_charge_windup_direction_frames[];
extern u8 kraken_spell_direction_frames[];

void update_linear_motion_effect(KrakenParticleBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);

extern u8 kraken_hop_direction_frames[];

/* Animation group of the hidden child sprite in the Kraken sleep action. */
enum KrakenChildGroup {
    KRAKEN_SLEEP_CHILD_GROUP = 0x27, /* Select the same clip at creation and whenever the sleeping child reappears */
};

#endif
