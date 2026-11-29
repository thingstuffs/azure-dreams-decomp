#ifndef INCLUDE_DUNGEON_MODULES_OVL_CCB000_H
#define INCLUDE_DUNGEON_MODULES_OVL_CCB000_H

#include "shared/dungeon_effect_status.h"
struct ObjectPosition;
struct SpriteFrameState;
struct GrayFadeSpriteBody;
struct RadialBandSegment;
struct ActorRecord;
struct SpriteFrameState;

/* Contracts owned by src/dungeon/modules/ovl_ccb000.c. */
#include "modules/dungeon_ovl_ccb000.h"

void expand_then_shrink_effect(void *effect, void *unused, SpriteFrameState *visual);
void update_block_motion_and_facing_slot_c(ActorRecord *entity, struct ObjectPosition *motion, SpriteFrameState *sprite);
void begin_block_hop_slot_c(ActorRecord *state, ObjectPosition *unused_position, CL_CCB000_80171F58_S_80171F58_1 *render_state, ActorRecord *entity);
void finish_block_tile_move_slot_c(struct ActorRecord *state_arg,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void update_block_attack_slot_c(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void create_gray_fading_sprite_slot_c(void *unused_context, struct ObjectPosition *source_pos, struct SpriteFrameState *unused_value, s16 scale);
void draw_shaded_effect_quad_slot_c(struct RadialBandSegment *quad, struct ObjectPosition *position, SpriteFrameState *render_info, s16 depth_bias);
s32 draw_linked_effect_quads_slot_c(void *point, struct ObjectPosition *position, SpriteFrameState *color);
void update_flashing_effect_segment_slot_c(struct RadialBandSegment *effect, ObjectPosition *position, struct SpriteFrameState *effect_param);
void create_segmented_effect_rings_slot_c(CL_CCB000_80174724_S_80C96F24_0 *owner, struct ObjectPosition *origin, SpriteFrameState *entity);
void restore_scene_tint_slot_c(MonsterTintTransition *task, ObjectPosition *context, SpriteFrameState *input);

#endif
