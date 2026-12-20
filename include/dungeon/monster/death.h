#ifndef DUNGEON_MONSTER_DEATH_H
#define DUNGEON_MONSTER_DEATH_H

/* Function contracts owned by src/dungeon/monster/death/ (decision 74; maintained by tools/headers). */
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/actor/callback.h"
/* Body of the 0x211 node created by create_parent_return_effect. */
typedef struct ParentReturnEffectBody {
    s32 base_color; /* the packed colour word; the fade reads its red, green and blue bytes */
    /* UNION: advance_effect_toward_target writes the red, green and blue bytes of color on its node body and
     * then copies the same word to output_color. */
    union {
        s32 packed;
        struct { s8 red, green, blue; u8 unk_07; } channels;
    } color;
    s32 output_color;
    u8 unk_0C[0x8];
    s16 unk_14;
    u8 unk_16[0x1C];
    s16 fade_level;
    u8 unk_34[0x2];
    s16 target_x;
    s16 target_y;
    u16 target_z;
    u8 unk_3C[0x4];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_x;
    s32 acceleration_y;
    s32 acceleration_z;
} ParentReturnEffectBody;

typedef struct DeathSpellSpriteSource {
    u32 words[3];
} __attribute__((packed)) DeathSpellSpriteSource;

extern DeathSpellSpriteSource death_spell_effect_sprite_source;

/* Body of the 0x212 node cast_death_targeted_spell creates; update_shrinking_fading_death_effect
 * scales its base colour by the ticks left over the duration while the sprite shrinks. */
typedef struct DeathShrinkFadeBody {
    u8 pad_00[0x2];
    u8 base_red;
    u8 base_green;
    u8 base_blue;
    u8 pad_05[0x15];
    s16 ticks_left;
    s16 duration;
    u8 pad_1E[0xA];
    DeathSpellSpriteSource sprite_source;
} DeathShrinkFadeBody;

void update_entity_motion_facing_and_ground(ActorRecord *entity, ObjectPosition *motion,
                                            SpriteFrameState *sprite);
void update_entity_movement_animation_and_ground(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite);








void advance_effect_toward_target(ParentReturnEffectBody *effect, ObjectPosition *position);
void finish_staged_jump_at_tile_center(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);



void wait_death_mp_and_animate(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *animation, ActorRecord *entity);

void initialize_object_and_clear_state(ActorRecord *object, ObjectPosition *position, SpriteFrameState *init_context, ActorRecord *actor);

/* Directional frame entries; the full allocation extent is not inferred. */
extern u8 death_frame_set[];

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
struct ObjectNodeHeader;
void create_parent_return_effect(struct ObjectNodeHeader *parent_obj, s16 effect_param, s32 initial_value, s16 duration, s16 offset_x, s16 offset_y, s16 offset_z);
void spawn_parent_offset_random_motion_effect(struct ObjectNodeHeader *parent_arg, register s16 effect_param_arg, register s32 state_value_arg, register s32 unused_arg, register s32 offset_x_arg, register s32 offset_y_arg, register s32 offset_z_arg);

void advance_entity_path_state(ActorRecord *motion_state, ObjectPosition *unused, SpriteFrameState *entity, ActorRecord *path_state);
void begin_death_attack(ActorRecord *action_state, ObjectPosition *effect_context, SpriteFrameState *action_context, ActorRecord *actor);
s32 try_death_attack(ActorRecord *action_state, ObjectPosition *effect_arg, SpriteFrameState *target, ActorRecord *actor);
void dispatch_death_actions(ActorRecord *motion_in, ObjectPosition *context_in, SpriteFrameState *entity_in, ActorRecord *actor_in);

extern u8 death_leap_windup_direction_frames[8];
void death_slot_a_action_resume_address(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);
extern u8 death_slot_a_defeat_direction_frames[8];
extern u8 death_slot_a_direction_frames[8];
extern u8 death_slot_a_hurt_direction_frames[8];
extern u8 death_slot_a_leap_land_direction_frames[8];
extern u8 death_slot_a_leap_launch_direction_frames[8];
extern u8 death_slot_a_leap_recover_direction_frames[8];
void death_slot_b_action_resume_address(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);
extern u8 death_slot_b_defeat_direction_frames[8];
extern u8 death_slot_b_direction_frames[8];
extern u8 death_slot_b_hurt_direction_frames[8];
extern u8 death_slot_b_leap_land_direction_frames[8];
extern u8 death_slot_b_leap_launch_direction_frames[8];
extern u8 death_slot_b_leap_recover_direction_frames[8];
void death_slot_c_action_resume_address(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);
extern u8 death_slot_c_defeat_direction_frames[8];
extern u8 death_slot_c_direction_frames[8];
extern u8 death_slot_c_hurt_direction_frames[8];
extern u8 death_slot_c_leap_land_direction_frames[8];
extern u8 death_slot_c_leap_launch_direction_frames[8];
extern u8 death_slot_c_leap_recover_direction_frames[8];
void death_slot_d_action_resume_address(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);
extern u8 death_slot_d_defeat_direction_frames[8];
extern u8 death_slot_d_direction_frames[8];
extern u8 death_slot_d_hurt_direction_frames[8];
extern u8 death_slot_d_leap_land_direction_frames[8];
extern u8 death_slot_d_leap_launch_direction_frames[8];
extern u8 death_slot_d_leap_recover_direction_frames[8];
void death_slot_e_action_resume_address(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);
extern u8 death_slot_e_defeat_direction_frames[8];
extern u8 death_slot_e_direction_frames[8];
extern u8 death_slot_e_hurt_direction_frames[8];
extern u8 death_slot_e_leap_land_direction_frames[8];
extern u8 death_slot_e_leap_launch_direction_frames[8];
extern u8 death_slot_e_leap_recover_direction_frames[8];
void death_slot_f_action_resume_address(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);
extern u8 death_slot_f_defeat_direction_frames[8];
extern u8 death_slot_f_direction_frames[8];
extern u8 death_slot_f_hurt_direction_frames[8];
extern u8 death_slot_f_leap_land_direction_frames[8];
extern u8 death_slot_f_leap_launch_direction_frames[8];
extern u8 death_slot_f_leap_recover_direction_frames[8];
/* Shrinking particle update and its entry in the item use image. */
void update_shrinking_fading_death_effect(DeathShrinkFadeBody *effect, ObjectPosition *position,
                                          SpriteFrameState *sprite);
void D_80171080(DeathShrinkFadeBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void D_801713A8(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

extern ActorActionHandler death_callbacks[];
extern ActorActionHandler death_slot_a_callbacks[];
extern ActorActionHandler death_slot_b_callbacks[];
extern ActorActionHandler death_slot_c_callbacks[];
extern ActorActionHandler death_slot_d_callbacks[];
extern ActorActionHandler death_slot_e_callbacks[];
extern ActorActionHandler death_slot_f_callbacks[];

#endif
