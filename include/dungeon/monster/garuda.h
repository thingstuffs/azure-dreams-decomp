#ifndef DUNGEON_MONSTER_GARUDA_H
#define DUNGEON_MONSTER_GARUDA_H

/* Function contracts owned by src/dungeon/monster/garuda/ (decision 74; maintained by tools/headers). */
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* The paired move stores its selected actor across the two scratch
 * halfwords at +0xA8 and +0xAA. */
typedef struct GarudaPartnerLinkView {
    u8 pad_00[0xA8];
    ActorRecord *partner;
} GarudaPartnerLinkView;

void update_garuda_actor(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite);




void wait_garuda_mp_and_animate(ActorRecord *entity, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *actor);

void update_creature_animation_action(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite_arg, ActorRecord *creature);

void begin_garuda_walk(ActorRecord *owner, ObjectPosition *unused, SpriteFrameState *part, ActorRecord *actor);
void *spawn_garuda_slot_a(s16 spawn_flags, s16 attr_a, s16 attr_b, s16 attr_c);
void *spawn_garuda_slot_f(s16 flags, s16 kind_id, s16 variant, s16 spawn_value);

void complete_timed_tile_movement(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);

extern u8 garuda_frame_set[];

extern u8 D_801748F0[];
extern u8 D_801748F8[];

extern ActorActionHandler garuda_callbacks[];

void *spawn_garuda_slot_c(s16 flags, s16 kind_id, s16 variant, s16 spawn_value);
void *spawn_garuda_slot_d(s16 flags, s16 kind_id, s16 variant, s16 spawn_value);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Linked copy of update_garuda_actor. */
void func_8014CA78(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* update_creature_animation_action at 0x8014D058. */
void update_creature_animation_and_action(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

extern u8 garuda_walk_direction_frames[9];
extern u8 garuda_walk_infix_text[16];

#endif
