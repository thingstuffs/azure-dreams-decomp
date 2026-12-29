#ifndef INCLUDE_DUNGEON_MODULES_OVL_CB9000_H
#define INCLUDE_DUNGEON_MODULES_OVL_CB9000_H

#include "shared/dungeon_effect_status.h"
struct ObjectPosition;
struct SpriteFrameState;
struct RadialBandSegment;
struct ObjectPosition;
struct SpriteFrameState;
struct ActorRecord;

/* Functions defined in src/dungeon/modules/ovl_cb9000.c. */
#include "modules/dungeon_ovl_cb9000.h"

void update_block_motion_and_facing_slot_f(ActorRecord *entity, struct ObjectPosition *motion, SpriteFrameState *sprite);
void dispatch_block_turn_actions_slot_f(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void begin_block_hop_slot_f(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *render_state, ActorRecord *entity);
void finish_block_tile_move_slot_f(struct ActorRecord *body,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void update_block_spell_slot_f(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite,
    struct ActorRecord *actor);
void create_gray_fading_sprite_slot_f(struct RadialBandSegment *unused_context, struct ObjectPosition *source_pos, struct SpriteFrameState *unused_sprite, s16 scale);
void draw_shaded_effect_quad_slot_f(struct RadialBandSegment *quad, struct ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias);
s32 draw_linked_effect_quads_slot_f(struct RadialBandSegment *segment, struct ObjectPosition *position, SpriteFrameState *sprite);
void update_flashing_effect_segment_slot_f(struct RadialBandSegment *effect, ObjectPosition *position, struct SpriteFrameState *sprite);
void create_segmented_effect_rings_slot_f(ActorRecord *actor, struct ObjectPosition *origin, SpriteFrameState *unused_sprite);
void begin_block_replacement_slot_f(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_render_state, ActorRecord *entity);
void restore_scene_tint_slot_f(MonsterTintTransition *task, ObjectPosition *unused_position, SpriteFrameState *sprite);
void update_block_replacement_slot_f(ActorRecord *body, struct ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

#endif
