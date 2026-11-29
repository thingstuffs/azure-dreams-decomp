#ifndef INCLUDE_DUNGEON_MODULES_OVL_CB9000_H
#define INCLUDE_DUNGEON_MODULES_OVL_CB9000_H

#include "shared/dungeon_effect_status.h"
struct ObjectPosition;
struct SpriteFrameState;
struct GrayFadeSpriteBody;
struct RadialBandSegment;
struct ObjectPosition;
struct SpriteFrameState;
struct ActorRecord;

/* Contracts owned by src/dungeon/modules/ovl_cb9000.c. */
#include "modules/dungeon_ovl_cb9000.h"

void expand_then_shrink_effect(void *effect, void *unused, SpriteFrameState *visual);
void update_block_motion_and_facing_slot_f(ActorRecord *entity, struct ObjectPosition *motion, SpriteFrameState *sprite);
void dispatch_block_turn_actions_slot_f(CL_CB9000_8017102C_S_8017102C_0 *state, void *motion, CL_CB9000_8017102C_S_8017102C_2 *sprite, struct ActorRecord *actor);
void begin_block_hop_slot_f(ActorRecord *state, ObjectPosition *unused_position, CL_CB9000_80171F58_S_80171F58_1 *render_state, ActorRecord *entity);
void finish_block_tile_move_slot_f(struct ActorRecord *state_arg,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void update_block_spell_slot_f(struct ActorRecord *work, struct ObjectPosition *position, struct SpriteFrameState *entity,
    CL_CB9000_80172BCC_S_func_80C953CC_4 *actor);
void create_gray_fading_sprite_slot_f(void *unused_context, struct ObjectPosition *source_pos, struct SpriteFrameState *unused_value, s16 scale);
void draw_shaded_effect_quad_slot_f(struct RadialBandSegment *quad, struct ObjectPosition *position, SpriteFrameState *render_info, s16 depth_bias);
s32 draw_linked_effect_quads_slot_f(void *point, struct ObjectPosition *position, SpriteFrameState *color);
void update_flashing_effect_segment_slot_f(struct RadialBandSegment *effect, ObjectPosition *position, struct SpriteFrameState *effect_param);
void create_segmented_effect_rings_slot_f(CL_CB9000_80174724_S_80C96F24_0 *owner, struct ObjectPosition *origin, SpriteFrameState *entity);
void begin_block_action_23_slot_f(S_80174B3C_1 *state, ObjectPosition *unused_position, void *unused_render_state, struct ActorRecord *entity);
void restore_scene_tint_slot_f(MonsterTintTransition *task, ObjectPosition *context, SpriteFrameState *input);
void update_block_replacement_slot_f(CL_CB9000_80174D14_S_80C97514_0 *state, struct ObjectPosition *position, SpriteFrameState *entity, ActorRecord *actor);

#endif
