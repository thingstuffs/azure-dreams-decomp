#ifndef DUNGEON_MONSTER_HIKEWNE_H
#define DUNGEON_MONSTER_HIKEWNE_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/callback.h"

/* Monster-owned imports; preserve their registered declaration contracts. */
extern u8 hikewne_alt_direction_frames[];

void choose_hovering_monster_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data);

/* Slows directional motion, then recenters the entity on its tile. */
void update_monster_recoil_toward_attacker(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);


void update_sleeping_hovering_monster_with_landing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_hovering_monster_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);



void update_entity_behavior_movement_and_height(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite);
void update_entity_movement_and_ground(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite);

void walk_hovering_monster_to_tile(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *source, ActorRecord *target);

void update_hikewne_actor_behavior(ActorRecord *actor_arg, ObjectPosition *context_arg, SpriteFrameState *sprite_arg, ActorRecord *actor);

/* Functions and data declared for other files. */
void advance_actor_along_queued_path(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_hikewne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
s16 resolve_monster_turn_choice(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg);
s16 try_hikewne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data);

void advance_hikewne_attack_animation(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data);

extern u8 hikewne_item_use_direction_frames[];
extern u8 hikewne_motion_frame_set[];
extern u8 hikewne_sleep_transition_direction_frames[];

extern ActorActionHandler hikewne_behavior_handlers[];
extern ActorActionHandler hikewne_slot_f_behavior_handlers[];

void create_tracking_fade_sprite(ActorRecord *unused_body, ObjectPosition *source_pos, SpriteFrameState *sprite_template, ActorRecord *actor);
void update_directional_sprite_state_and_signals(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Linked copies of choose_hovering_monster_move. */
void func_80171854(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_8015F854(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* Linked copies of resolve_monster_turn_choice. */
s16 func_8016066C(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, s32);
s16 func_80173EAC(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, s32);

/* ActorRecord.action_phase of ACTOR_STATE_ASLEEP in update_sleeping_hovering_monster_with_landing, which Hikewne and
 * Beldo share. */
enum HoveringSleepPhase {
    HOVERING_SLEEP_BEGIN = 0, /* wait for the end of the running frames */
    HOVERING_SLEEP_SINK = 1, /* wait for the height to reach 0 */
    HOVERING_SLEEP_LIE_DOWN = 2, /* wait three ticks */
    HOVERING_SLEEP_WAIT = 3, /* wait asleep; if it is off screen when the sleep ends, give control back at once */
    HOVERING_SLEEP_WAKE = 4, /* wait for the end of the first frames after the sleep */
    HOVERING_SLEEP_END = 5, /* wait five ticks, then give control back */
};

#endif
