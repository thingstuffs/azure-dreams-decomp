#ifndef DUNGEON_MONSTER_KEWNE_UNCACHED_H
#define DUNGEON_MONSTER_KEWNE_UNCACHED_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"



/* What Kewne has explained on the first floor, each once: at a place, or when the player does or owns the thing.
 * The subjects are those of the scripts. */
enum KewneExplanation {
    KEWNE_TOLD_RUN = 2, /* running */
    KEWNE_TOLD_TURN = 4, /* turning on the spot */
    KEWNE_TOLD_EQUIP = 0x10, /* putting on weapons and armour, when the player has a Copper Sword */
    KEWNE_TOLD_LIFT = 0x20, /* lifting, putting down and throwing */
    KEWNE_TOLD_TRAPS = 0x40,
    KEWNE_TOLD_EGG = 0x80, /* hatching, when the player has a Pulunpa egg */
    KEWNE_TOLD_BALL = 0x100, /* magic balls, when the player has a Fire Ball */
    KEWNE_TOLD_ABILITIES = 0x200, /* the three abilities of a familiar */
    KEWNE_TOLD_HEIGHT = 0x400, /* attacks from above */
    KEWNE_TOLD_CAMERA = 0x800,
    KEWNE_TOLD_MAP = 0x1000,
    KEWNE_TOLD_FOOD = 0x2000, /* how a familiar gets HP and MP back */
    KEWNE_TOLD_WAIT = 0x4000, /* resting */
    KEWNE_TOLD_COMMANDS = 0x8000, /* the AI command and orders for one turn */
    KEWNE_TOLD_ATTACK = 0x10000, /* at most three tiles from the Pulunpa on each axis */
    KEWNE_PULUNPA_AWAKE = 0x20000 /* the player came to the passage: the Pulunpa behind it is no longer kept asleep */
};

enum KewneTalkState {
    KEWNE_TALK_NONE = 0,
    KEWNE_TALK_RUNS = 1,
    KEWNE_TALK_FACES_PLAYER = 2, /* Kewne turns to the player; the player turns to Kewne only in ACTOR_STATE_NO_OP */
    KEWNE_TALK_ENDS = 3 /* tries to go to a free tile again */
};

struct ObjectNodeHeader;
void func_801753DC(struct ObjectNodeHeader *source, s16 *source_facing);

void advance_kewne_uncached_trail_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_kewne_uncached_ellipse_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void advance_kewne_uncached_lunge_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void dispatch_kewne_uncached_actions(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);

extern u8 kewne_uncached_slot_a_reset_direction_frames[];
extern u8 kewne_uncached_slot_f_reset_direction_frames[];

extern u8 kewne_uncached_ellipse_attack_rise_direction_frames[8];
extern u8 kewne_uncached_ellipse_attack_strike_direction_frames[8];
extern u8 kewne_uncached_lunge_attack_direction_frames[];
extern u8 kewne_uncached_trail_attack_leap_direction_frames[];
extern u8 kewne_uncached_trail_attack_recover_direction_frames[];
extern u8 kewne_uncached_trail_attack_strike_direction_frames[];
extern u8 kewne_uncached_slot_a_hurt_direction_frames[];
extern u8 kewne_uncached_slot_a_idle_direction_frames[];
extern u8 kewne_uncached_slot_a_sleep_direction_frames[];
extern u8 kewne_uncached_slot_a_spell_direction_frames[];
extern u8 kewne_uncached_slot_a_turn_direction_frames[];
extern u8 kewne_uncached_slot_b_hurt_direction_frames[];
extern u8 kewne_uncached_slot_b_reset_direction_frames[];
extern u8 kewne_uncached_slot_b_sleep_direction_frames[];
extern u8 kewne_uncached_slot_b_spell_direction_frames[];
extern u8 kewne_uncached_slot_b_turn_direction_frames[];
extern u8 kewne_uncached_slot_c_hurt_direction_frames[];
extern u8 kewne_uncached_slot_c_reset_direction_frames[];
extern u8 kewne_uncached_slot_c_sleep_direction_frames[];
extern u8 kewne_uncached_slot_c_spell_direction_frames[];
extern u8 kewne_uncached_slot_c_turn_direction_frames[];
extern u8 kewne_uncached_slot_d_hurt_direction_frames[];
extern u8 kewne_uncached_slot_d_reset_direction_frames[];
extern u8 kewne_uncached_slot_d_sleep_direction_frames[];
extern u8 kewne_uncached_slot_d_spell_direction_frames[];
extern u8 kewne_uncached_slot_d_turn_direction_frames[];
extern u8 kewne_uncached_slot_e_hurt_direction_frames[];
extern u8 kewne_uncached_slot_e_reset_direction_frames[];
extern u8 kewne_uncached_slot_e_sleep_direction_frames[];
extern u8 kewne_uncached_slot_e_spell_direction_frames[];
extern u8 kewne_uncached_slot_e_turn_direction_frames[];
extern u8 kewne_uncached_slot_f_hurt_direction_frames[];
extern u8 kewne_uncached_slot_f_idle_direction_frames[];
extern u8 kewne_uncached_slot_f_sleep_direction_frames[];
extern u8 kewne_uncached_slot_f_spell_direction_frames[];
extern u8 kewne_uncached_slot_f_turn_direction_frames[];

void update_actor_animation_and_dispatch_actions(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
void dispatch_kewne_uncached_actions_slot_c(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
void dispatch_kewne_uncached_actions_slot_b(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
void dispatch_kewne_uncached_actions_slot_e(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
void dispatch_kewne_uncached_actions_slot_d(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
void choose_kewne_uncached_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 kewne_uncached_turn_direction_frames[];
extern u8 kewne_uncached_hurt_direction_frames[];
extern u8 kewne_uncached_sleep_direction_frames[];
extern u8 kewne_uncached_spell_direction_frames[];
extern u8 kewne_uncached_turn_direction_frames[];

void func_801550A8(ActorRecord *controller, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *actor);

void func_8016F078(void *, void *, void *, void *);
void func_8015D078(void *, void *, void *, void *);
void func_80154510(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void func_801546C8(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);
s16 func_80154E10(ActorRecord *action_state, ObjectPosition *action_param, SpriteFrameState *visual_data, ActorRecord *actor);
s16 func_801551CC(void *, void *, void *, void *);
void func_80157078(void *, void *, void *, void *);
void func_80169078(void *, void *, void *, void *);
void func_80163078(void *, void *, void *, void *);

extern u8 kewne_uncached_idle_direction_frames[16];
void update_kewne_uncached_parent_motion(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* Starts the standing frames at the first one, and the bob of the hover with no height and no ticks. */
#define RESET_KEWNE_IDLE(actor, sprite, frames, facing) { \
    SELECT_VIEW_FRAMES(sprite, frames, facing); \
    (sprite)->frame_ticks = 1; \
    (actor)->action_work.parts.high = 0; \
    (actor)->action_count = 0; \
}

#endif
