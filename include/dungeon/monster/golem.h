#ifndef DUNGEON_MONSTER_GOLEM_H
#define DUNGEON_MONSTER_GOLEM_H

/* Prototypes of the functions defined in src/dungeon/monster/golem/. */
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"

/* The two placed move selectors return a status. The parent motion step returns no value. */
s32 func_801727D8(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move);
void func_80174698(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *owner);

/* The Golem overlay dispatches this address through the actor action handler. */
void golem_action_continuation_address(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

typedef struct CopiedRenderObjectBody {
    s16 phase;
    u16 frames;
    ObjectPosition *source_state;
    SpriteFrameState *render_data;
} CopiedRenderObjectBody;

typedef struct RandomizedOffsetObjectBody {
    s16 phase;
    s16 phase_ticks;
    s16 travel_steps;
    s16 elevation_angle;
    s16 azimuth_angle;
    u16 attach_offset_x;
    u16 attach_offset_y;
    s16 attach_offset_z;
    u8 pad_10[0x18];
    Fixed1616 unk_28;
    Fixed1616 unk_2C;
    Fixed1616 unk_30;
    s32 unk_34;
    s32 unk_38;
    s32 unk_3C;
    ActorRecord *owner;
    ObjectPosition *owner_position;
    SpriteFrameState *owner_sprite;
    ActorRecord *source_actor;
} RandomizedOffsetObjectBody;

s32 attempt_actor_action_and_display(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *acting_actor);
s32 create_copied_render_object(ActorRecord *owner, ObjectPosition *origin, SpriteFrameState *source_sprite);
s32 initialize_directional_animation_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite_ptr, ActorRecord *entity_ptr);
s32 scan_forward_tiles_for_target(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);




void advance_actor_height_arc(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_copied_render_object(CopiedRenderObjectBody *body, ObjectPosition *position, SpriteFrameState *sprite);
void update_line_effect_toward_target(RandomizedOffsetObjectBody *motion, ObjectPosition *position, SpriteFrameState *context);
void draw_randomized_shaded_polylines(ObjectPosition *start_pos, ObjectPosition *end_pos);
void *create_randomized_offset_object(ActorRecord *actor, ObjectPosition *origin, SpriteFrameState *sprite);

void update_golem_actor_behavior(struct ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void func_80170E94(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *stats); /* Viper's bank-local action dispatcher. */

/* Directional frame entries; the full allocation extent is not inferred. */
extern u8 golem_frame_set_1[];
s32 consume_pending_flag(ActorRecord *body, ActorRecord *flag_actor);
void finish_successful_actor_action(ActorRecord *action_entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void * create_actor_animation_effect(ActorRecord *unused_actor, ObjectPosition *position, SpriteFrameState *sprite);

#include "records/Rec_D_80082E80.h"
#include "dungeon/actor/callback.h"
void *create_large_animation_effect(ActorRecord *unused_actor, ObjectPosition *position, SpriteFrameState *source_sprite);

void advance_timed_directional_reset(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_golem_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void advance_multi_stage_actor_effect(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *incoming_actor);


void golem_particle_update_address(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

void D_80175018(RandomizedOffsetObjectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

extern ActorActionHandler golem_behavior_handlers[];

void *create_golem_actor(s16 spawn_flags, s32 tile_x, s32 tile_y, s32 spawn_height);

void initialize_directional_action_state(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum GolemState {
    GOLEM_STATE_IDLE_POSE = 0x17, /* pose when the player has stood in the idle pose */
    GOLEM_STATE_CHARGE = 0x18, /* charge for the ranged attack */
    GOLEM_STATE_CHARGED = 0x19, /* charged: the next special action is the ranged attack, any other drops the charge */
    GOLEM_STATE_RANGED_ATTACK = 0x1A, /* effect that runs along the tiles ahead */
};

#endif
