#ifndef DUNGEON_MONSTER_HIKEWNE_H
#define DUNGEON_MONSTER_HIKEWNE_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/callback.h"

/* Frames for the second half of Hikewne's idle animation. */
extern u8 hikewne_alt_direction_frames[];

void choose_hovering_monster_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                  ActorRecord *actor);

/* Slows directional motion, then recenters the entity on its tile. */
void update_monster_recoil_toward_attacker(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                           ActorRecord *actor);

void update_sleeping_hovering_monster_with_landing(ActorRecord *body, ObjectPosition *position,
                                                   SpriteFrameState *sprite, ActorRecord *actor);

void update_hovering_monster_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor);

void update_hikewne_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

void walk_hovering_monster_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                   ActorRecord *actor);

void update_hikewne_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void advance_actor_along_queued_path(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                     ActorRecord *actor);
void begin_hikewne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 resolve_monster_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move);
s16 try_hikewne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_hikewne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 hikewne_spell_swing_direction_frames[];
extern u8 hikewne_defeat_direction_frames[];
extern u8 hikewne_sleep_transition_direction_frames[];

extern ActorActionHandler hikewne_behavior_handlers[];

void create_tracking_fade_sprite(ActorRecord *unused_body, ObjectPosition *source_pos,
                                 SpriteFrameState *sprite_template, ActorRecord *actor);
void update_carried_hikewne(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Linked copy of choose_hovering_monster_move. */
void func_80171854(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* ActorRecord.action_phase of ACTOR_STATE_ASLEEP in update_sleeping_hovering_monster_with_landing, which Hikewne and
 * Beldo share. */
enum HoveringSleepPhase {
    HOVERING_SLEEP_BEGIN = 0, /* wait for the running animation to loop or end, or for the sprite to go off screen */
    HOVERING_SLEEP_SINK = 1, /* wait for the height to reach 0 */
    HOVERING_SLEEP_LIE_DOWN = 2, /* wait three ticks */
    HOVERING_SLEEP_WAIT = 3, /* wait asleep; if it is off screen when the sleep ends, give control back at once */
    HOVERING_SLEEP_WAKE = 4, /* wait for the first frames after the sleep to end, or for the sprite to go off screen */
    HOVERING_SLEEP_END = 5, /* wait five ticks, then give control back */
};

#endif
