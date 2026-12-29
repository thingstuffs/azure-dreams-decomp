#ifndef INCLUDE_DUNGEON_MODULES_OVL_CCB000_H
#define INCLUDE_DUNGEON_MODULES_OVL_CCB000_H

#include "shared/dungeon_effect_status.h"
struct ObjectPosition;
struct SpriteFrameState;
struct RadialBandSegment;
struct ActorRecord;
struct SpriteFrameState;

/* Functions defined in src/dungeon/modules/ovl_ccb000.c. */
#include "modules/dungeon_ovl_ccb000.h"

void update_block_motion_and_facing_slot_c(ActorRecord *entity, struct ObjectPosition *motion, SpriteFrameState *sprite);
void begin_block_hop_slot_c(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *render_state, ActorRecord *entity);
void finish_block_tile_move_slot_c(struct ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void create_gray_fading_sprite_slot_c(struct RadialBandSegment *unused_context, struct ObjectPosition *source_pos, struct SpriteFrameState *unused_sprite, s16 scale);
void draw_shaded_effect_quad_slot_c(struct RadialBandSegment *quad, struct ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias);
s32 draw_linked_effect_quads_slot_c(struct RadialBandSegment *segment, struct ObjectPosition *position, SpriteFrameState *sprite);
void update_flashing_effect_segment_slot_c(struct RadialBandSegment *effect, ObjectPosition *position, struct SpriteFrameState *sprite);
void create_segmented_effect_rings_slot_c(ActorRecord *actor, struct ObjectPosition *origin, SpriteFrameState *unused_sprite);
void restore_scene_tint_slot_c(MonsterTintTransition *task, ObjectPosition *unused_position, SpriteFrameState *sprite);

#endif
