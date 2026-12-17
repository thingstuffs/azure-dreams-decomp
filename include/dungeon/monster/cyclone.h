#ifndef DUNGEON_MONSTER_CYCLONE_H
#define DUNGEON_MONSTER_CYCLONE_H

#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

/* Monster-owned imports; preserve their registered declaration contracts. */
extern u8 cyclone_direction_frames[];
extern u8 cyclone_view_direction_entries[];

/* Radial motion state stored at node body +0. */
typedef struct RandomizedMotionObjectBody {
    u16 update_count;
    u8 pad_02[0x2];
    s16 phase;
    u16 radius;
    u16 radius_growth;
} RandomizedMotionObjectBody;

/* Direction, delay, and scale phase for the delayed directional render object. */
typedef struct DirectionalRenderObjectBody {
    s16 phase;
    s16 ticks;
    s16 facing_angle;
} DirectionalRenderObjectBody;

struct DirectionalClutEffectBody;
void advance_cyclone_frame_effect(struct DirectionalClutEffectBody *anim_state, ObjectPosition *motion, SpriteFrameState *sprite);

void advance_cyclone_lunge_attack(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *actor);

void attempt_actor_directional_action(ActorRecord *action_state, ObjectPosition *action_ctx, SpriteFrameState *sprite, ActorRecord *actor);

void fade_reshape_and_remove_entity(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);

void *create_directional_target_object(ActorRecord *emitter, ObjectPosition *position, SpriteFrameState *sprite);
ObjectNodeHeader *create_directional_effect(ActorRecord *body, ObjectPosition *initial_motion, SpriteFrameState *render_source);
ObjectNodeHeader *create_offset_directional_effect(ActorRecord *body, ObjectPosition *position, SpriteFrameState *render_context);
ObjectNodeHeader *create_directional_render_object(ActorRecord *direction_src, ObjectPosition *initial_data, SpriteFrameState *render_ref);
ObjectNodeHeader *create_source_adjusted_motion_object(ActorRecord *actor, ObjectPosition *start_pos, SpriteFrameState *source);
ObjectNodeHeader *create_source_to_owner_sprite(ActorRecord *owner, ObjectPosition *position, SpriteFrameState *sprite);
void advance_target_interaction(ActorRecord *action, ObjectPosition *scene, SpriteFrameState *sprite, ActorRecord *actor);
void wait_cyclone_mp_and_animate(ActorRecord *actor, ObjectPosition *action_ctx, SpriteFrameState *anim, ActorRecord *entity);

void dispatch_cyclone_actions(ActorRecord *actor_arg, ObjectPosition *context_arg, SpriteFrameState *sprite_arg, ActorRecord *stats_arg);

/* Callback entry points. */
void advance_eight_tick_animation(struct DirectionalClutEffectBody *anim, ObjectPosition *motion, SpriteFrameState *sprite);
s32 request_random_slot_effect(ActorRecord *actor);
void *create_randomized_motion_object(ActorRecord *owner, ObjectPosition *initial_state);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
void advance_path_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_radial_motion_or_complete(RandomizedMotionObjectBody *motion, ObjectPosition *position, SpriteFrameState *object);
void grow_object_after_delay(DirectionalRenderObjectBody *animation, ObjectPosition *unused_position, SpriteFrameState *object);

void clear_actor_action_flag_and_animate(ActorRecord *action_state, ObjectPosition *action_context, SpriteFrameState *animation, ActorRecord *actor);
void begin_cyclone_attack(ActorRecord *action_state, ObjectPosition *action_ctx, SpriteFrameState *sprite, ActorRecord *actor);
s32 search_ahead_and_start_action(ActorRecord *action_state, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *actor);
void update_action_state_direction_specific(ActorRecord *action_state, ObjectPosition *action_param, SpriteFrameState *sprite, ActorRecord *actor);

struct Actor;
void update_cyclone_actor(struct ActorRecord *input_actor, ObjectPosition *input_motion, SpriteFrameState *input_entity);

s32 clear_anorexia_if_present(ActorRecord *object);
void show_entity_message_with_prefix(s32 dispatch_mode, ActorRecord *input);

/* Body of the directional effect nodes the cyclone creators make: an update step, the facing direction
 * (0-7) and the clut base the handlers offset by direction and step. */
typedef struct DirectionalClutEffectBody {
    u16 step;
    u8 pad02[2];
    s16 direction_index;
    u16 base_clut;
} DirectionalClutEffectBody;

extern u8 cyclone_attack_start_direction_frames[];
extern u8 cyclone_defeat_direction_frames[];
extern u8 dungeon_cyclone_exclamation_message[];
extern u8 cyclone_hurt_direction_frames[];
extern u8 cyclone_palette_row[];

extern u8 D_800E1F65[9];
extern u8 cyclone_anorexia_inflicted_suffix_text[];
extern u8 cyclone_anorexia_resisted_lead_text[];
extern u8 D_800E1FB9[9];
void D_80170AE8(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
void D_801751C4(DirectionalClutEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void D_80175480(DirectionalClutEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void D_8017573C(DirectionalRenderObjectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
extern u8 cyclone_wait_direction_frames[];

void show_entity_message(s32 alternate_message, ActorRecord *entity);

/* Linked copy of show_entity_message. */
void func_801763CC(s32, struct ActorRecord *);

#endif
