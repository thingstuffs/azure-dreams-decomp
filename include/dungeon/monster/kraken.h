#ifndef DUNGEON_MONSTER_KRAKEN_H
#define DUNGEON_MONSTER_KRAKEN_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"


/* Body of Kraken's recoil particle: update_actor_movement_and_emit_particles allocates the node, sets the
 * lifetime and installs update_linear_motion_effect, which counts it down and removes the node at zero. */
typedef struct KrakenParticleBody {
    /* PAD: Bytes 0x00-0x47 keep the body layout. No use after node clearing in source or traces. */
    u8 pad_00[0x48];
    u16 lifetime;
} KrakenParticleBody;

void update_directional_movement_and_settle(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);



void update_actor_animation_timers_and_transitions(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_actor_movement_and_emit_particles(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);

/* Callback entry points. */
void update_kraken_defeat(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void update_actor_callbacks_movement_and_terrain(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite_arg);

void update_actor_animation_and_dispatch(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *status);

extern u8 kraken_item_use_direction_frames[];

extern u8 kraken_charge_windup_direction_frames[];
void kraken_action_resume_address(ActorRecord *body, ObjectPosition *position,
                                  SpriteFrameState *sprite, ActorRecord *actor);
extern u8 kraken_spell_direction_frames[];

/* Particle updater and its entry in the spawning image. */
void update_linear_motion_effect(KrakenParticleBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);
void D_8017406C(KrakenParticleBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);

extern u8 kraken_hop_direction_frames[];

#endif
