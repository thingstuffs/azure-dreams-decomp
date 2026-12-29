#ifndef INCLUDE_DUNGEON_MODULES_OVL_CD7000_H
#define INCLUDE_DUNGEON_MODULES_OVL_CD7000_H

#include "shared/dungeon_effect_status.h"
struct ObjectPosition;
struct SpriteFrameState;
struct RadialBandSegment;
struct ObjectPosition;
struct ActorRecord;

/* Functions defined in src/dungeon/modules/ovl_cd7000.c. */
#include "modules/dungeon_ovl_cd7000.h"

void init_additive_gray_sprite_slot_a(ObjectNodeHeader *object, ActorRecord *owner, struct ObjectPosition *source_coords);
void update_block_motion_and_facing_slot_a(ActorRecord *entity, struct ObjectPosition *motion, SpriteFrameState *sprite);
void begin_block_hop_slot_a(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *render_state, ActorRecord *entity);
void update_block_attack_slot_a(ActorRecord *body, struct ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_block_spell_slot_a(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite,
    struct ActorRecord *actor);
void spin_and_fade_gray_sprite_slot_a(TimedPrimitiveFade *effect, ObjectPosition *unused_position, SpriteFrameState *sprite);
void create_gray_fading_sprite_slot_a(struct RadialBandSegment *unused_context, struct ObjectPosition *source_pos, struct SpriteFrameState *unused_sprite, s16 scale);
void draw_shaded_effect_quad_slot_a(struct RadialBandSegment *quad, struct ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias);
s32 draw_linked_effect_quads_slot_a(struct RadialBandSegment *segment, struct ObjectPosition *position, SpriteFrameState *sprite);
void update_flashing_effect_segment_slot_a(struct RadialBandSegment *effect, ObjectPosition *position, struct SpriteFrameState *sprite);
void create_segmented_effect_rings_slot_a(ActorRecord *actor, struct ObjectPosition *origin, SpriteFrameState *unused_sprite);
void restore_scene_tint_slot_a(MonsterTintTransition *task, ObjectPosition *unused_position, SpriteFrameState *sprite);

#endif
