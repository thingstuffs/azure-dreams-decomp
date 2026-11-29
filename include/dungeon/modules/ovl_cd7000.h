#ifndef INCLUDE_DUNGEON_MODULES_OVL_CD7000_H
#define INCLUDE_DUNGEON_MODULES_OVL_CD7000_H

#include "shared/dungeon_effect_status.h"
struct ObjectPosition;
struct SpriteFrameState;
struct GrayFadeSpriteBody;
struct RadialBandSegment;
struct ObjectPosition;
struct ActorRecord;

/* Contracts owned by src/dungeon/modules/ovl_cd7000.c. */
#include "modules/dungeon_ovl_cd7000.h"

void initialize_gray_sprite_copy_slot_a(CL_CD7000_8017087C_Object *object, struct ActorRecord *field60_value, struct ObjectPosition *source_coords);
void update_block_motion_and_facing_slot_a(ActorRecord *entity, struct ObjectPosition *motion, SpriteFrameState *sprite);
void begin_block_hop_slot_a(ActorRecord *state, ObjectPosition *unused_position, CL_CD7000_80171F58_S_80171F58_1 *render_state, ActorRecord *entity);
void update_block_attack_slot_a(CL_CD7000_801729A8_S_801729A8_0 *action, void *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_block_spell_slot_a(struct ActorRecord *work, struct ObjectPosition *position, struct SpriteFrameState *entity,
    CL_CD7000_80172BCC_S_func_80C953CC_4 *actor);
void spin_and_fade_gray_sprite_slot_a(struct GrayFadeSpriteBody *effect, s32 unused, SpriteFrameState *sprite);
void create_gray_fading_sprite_slot_a(void *unused_context, struct ObjectPosition *source_pos, s32 unused_value, s16 scale);
void draw_shaded_effect_quad_slot_a(struct RadialBandSegment *quad, struct ObjectPosition *position, SpriteFrameState *render_info, s16 depth_bias);
s32 draw_linked_effect_quads_slot_a(void *point, struct ObjectPosition *position, SpriteFrameState *color);
void update_flashing_effect_segment_slot_a(struct RadialBandSegment *effect, ObjectPosition *position, s32 effect_param);
void create_segmented_effect_rings_slot_a(CL_CD7000_80174724_S_80C96F24_0 *owner, struct ObjectPosition *origin, SpriteFrameState *entity);
void restore_scene_tint_slot_a(MonsterTintTransition *task, ObjectPosition *context, SpriteFrameState *input);

#endif
