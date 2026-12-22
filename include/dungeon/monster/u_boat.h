#ifndef DUNGEON_MONSTER_U_BOAT_H
#define DUNGEON_MONSTER_U_BOAT_H

#include "common.h"
#include "shared/vector.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Monster-owned imports; preserve their registered declaration contracts. */

/* Facing, countdown, and reference position for the spawned item-action effect. */
typedef struct ActorItemActionEffectBody {
    /* PAD: Bytes 0x00-0x29, 0x2C-0x93, 0x98-0xAB keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x2A];
    s16 facing_angle;
    u8 pad_2C[0x68];
    s16 direction_index;
    u16 ticks_remaining;
    u8 pad_98[0x14];
    void *reference_position;
} ActorItemActionEffectBody;

/* Phase, fade timer, and source link for U-Boat's two rotating aura effects. */
typedef struct UBoatAuraEffectBody {
    u8 pad_00[0x2C];
    s16 phase;
    u8 pad_2E[0x8];
    s16 ticks;
    s16 duration;
    u8 pad_3A[0x6];
    ActorRecord *owner;
    ObjectPosition *source;
    u8 pad_48[0x1A];
    SignedPair16 history[6]; /* Positions checked for repeated movement. */
} UBoatAuraEffectBody;



void advance_u_boat_action(ActorRecord *action, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity);

void leave_actor_aura_mode(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void update_actor_timed_tile_motion(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);



void advance_staged_actor_movement(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *record, ActorRecord *actor);
void enter_actor_aura_mode(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_actor_visual_motion(ActorRecord *body, ObjectPosition *motion_arg, SpriteFrameState *sprite);
void update_rotating_actor_aura(UBoatAuraEffectBody *effect, ObjectPosition *position, SpriteFrameState *visual);
void update_u_boat_aura_effect(UBoatAuraEffectBody *effect, ObjectPosition *position, SpriteFrameState *render_data);

void update_actor_timed_effect_action(ActorRecord *action, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_actor_movement_state(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor_arg);

void choose_and_execute_actor_step(ActorRecord *work_data, ObjectPosition *action_context, SpriteFrameState *position, ActorRecord *actor);

void create_owner_linked_directional_object(ActorRecord *owner_data, ObjectPosition *source_position, SpriteFrameState *source_sprite);
void update_actor_turn_and_action(ActorRecord *entity, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *actor);

/* Functions and data declared for other files. */
#include "records/Rec_func_800A9E70_arg0.h"
#include "dungeon/actor/callback.h"
s32 try_turn_actor_toward_target(ActorRecord *action_state, ObjectPosition *action_context, SpriteFrameState *target, ActorRecord *actor);

void update_actor_action_transition(ActorRecord *state, ObjectPosition *update_mode, SpriteFrameState *sprite, ActorRecord *entity);
void update_actor_movement_history(ActorRecord *motion, ObjectPosition *position, SpriteFrameState *record, ActorRecord *object);

void begin_u_boat_attack_action(ActorRecord *state, ObjectPosition *world_pos, SpriteFrameState *sprite, ActorRecord *actor);
void begin_actor_exclusive_action(ActorRecord *entity, ObjectPosition *unused_1, SpriteFrameState *unused_sprite, s32 unused_3, s32 requested_mode);
void prepare_actor_directional_action(ActorRecord *entity, ObjectPosition *action_param, SpriteFrameState *action_sprite, u8 *frame_table, ActorActionHandler fallback_handler);

void advance_aura_actor_turn_path(ActorRecord *actor, ObjectPosition *actor_slot, SpriteFrameState *entity_arg, ActorRecord *state_arg);
void complete_actor_action(ActorRecord *actor, ObjectPosition *unused_1, SpriteFrameState *unused_2, ActorRecord *entity);

void u_boat_timed_effect_update_address(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void D_800D58D8(ActorItemActionEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
extern u8 u_boat_item_action_effect_direction_frames[];
extern u8 u_boat_spell_direction_frames[];
void D_80170CEC(UBoatAuraEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

extern ActorActionHandler uboat_callbacks[];

#endif
