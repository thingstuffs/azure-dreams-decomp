#ifndef INCLUDE_DUNGEON_MODULES_OVL_CC5000_H
#define INCLUDE_DUNGEON_MODULES_OVL_CC5000_H

#include "shared/dungeon_effect_status.h"
struct ObjectPosition;
struct SpriteFrameState;
struct GrayFadeSpriteBody;
struct RadialBandSegment;
struct ActorRecord;
struct SpriteFrameState;

/* Contracts owned by src/dungeon/modules/ovl_cc5000.c. */
#include "modules/dungeon_ovl_cc5000.h"

void update_block_motion_and_facing_slot_d(ActorRecord *entity, struct ObjectPosition *motion, SpriteFrameState *sprite);
void dispatch_block_turn_actions_slot_d(CL_CC5000_8017102C_S_8017102C_0 *state, void *motion, CL_CC5000_8017102C_S_8017102C_2 *sprite, struct ActorRecord *actor);
void begin_block_hop_slot_d(ActorRecord *state, ObjectPosition *unused_position, CL_CC5000_80171F58_S_80171F58_1 *render_state, ActorRecord *entity);
void finish_block_tile_move_slot_d(struct ActorRecord *state_arg,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void update_block_attack_slot_d(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void create_gray_fading_sprite_slot_d(void *unused_context, struct ObjectPosition *source_pos, struct SpriteFrameState *unused_value, s16 scale);
void draw_shaded_effect_quad_slot_d(struct RadialBandSegment *quad, struct ObjectPosition *position, SpriteFrameState *render_info, s16 depth_bias);
s32 draw_linked_effect_quads_slot_d(void *point, struct ObjectPosition *position, SpriteFrameState *color);
void update_flashing_effect_segment_slot_d(struct RadialBandSegment *effect, ObjectPosition *position, struct SpriteFrameState *effect_param);
void create_segmented_effect_rings_slot_d(CL_CC5000_80174724_S_80C96F24_0 *owner, struct ObjectPosition *origin, SpriteFrameState *entity);
void begin_block_action_23_slot_d(S_80174B3C_1 *state, ObjectPosition *unused_position, void *unused_render_state, struct ActorRecord *entity);
void restore_scene_tint_slot_d(MonsterTintTransition *task, ObjectPosition *context, SpriteFrameState *input);
void update_block_replacement_slot_d(CL_CC5000_80174D14_S_80C97514_0 *state, struct ObjectPosition *position, SpriteFrameState *entity, ActorRecord *actor);

#endif
