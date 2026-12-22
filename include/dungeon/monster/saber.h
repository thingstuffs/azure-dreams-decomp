#ifndef DUNGEON_MONSTER_SABER_H
#define DUNGEON_MONSTER_SABER_H

#include "common.h"
#include "dungeon/monster/direction_offset.h"
#include "shared/vector.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"

/* Lifetime, facing, and reference position for selected-item effects. */
typedef struct SelectedItemActionEffectBody {
    /* PAD: Bytes 0x00-0x93, 0x98-0xA7 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x94];
    s16 facing;
    u16 ticks_remaining;
    u8 pad_98[0x10];
    void *reference_position;
} SelectedItemActionEffectBody;

/* The sprite moves toward its origin as its color and size fade. */
typedef struct ReturningSpriteEffect {
    SpriteColor color;
    u8 pad_04[4];
    s32 effect_value;
    u8 pad_0C[8];
    s16 effect_id;
    u8 pad_16[0x1C];
    s16 fade;
    s16 fade_duration;
    s16 origin_x;
    s16 origin_y;
    s16 origin_z;
    u8 pad_3C[4];
    s32 step[3];
    s32 step_delta[3];
} ReturningSpriteEffect;

void update_shrinking_sprite_effect(ReturningSpriteEffect *effect, ObjectPosition *position,
                                    SpriteFrameState *sprite);

extern EffectDirectionOffsets saber_direction_tile_offsets;

/* Monster-owned imports; preserve their registered declaration contracts. */
void saber_behavior_entry(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 saber_direction_frames[];
extern u8 saber_direction_frames_2[];





void advance_actor_hop_and_complete(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);


void advance_timed_entity_hop(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_saber_tile_hop(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void advance_saber_hit_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);

void update_actor_directional_animation(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity_in);





void advance_directional_effect_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_timed_animation_and_cleanup(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);



void advance_tile_movement_and_completion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_tile_movement_and_action_completion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void finish_saber_tile_move(ActorRecord *entity_arg, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor_arg);

void initialize_actor_facing_sprite(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void resolve_saber_hits_on_target_tile(ActorRecord *actor, s32 target_x, s32 target_y, s32 target_height);

void begin_saber_action_and_spend_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *anim_state, ActorRecord *actor);

void update_entity_callbacks_and_floor_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite);

extern u8 D_80174E04;

extern u8 saber_frame_set_1[];
extern u8 saber_action_direction_frames[];

void D_8014D728(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void D_80159728(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void D_80165728(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void D_8016B728(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void D_80171320(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

extern ActorActionHandler saber_callbacks[];

void *spawn_saber(s16 spawn_flags, s16 attr_a, s16 attr_b, s32 attr_c);
void saber_attack_actors_on_target_tile(ActorRecord *cursor, s32 tile_x, s32 tile_y, s16 target_height);
void advance_entity_along_stored_path(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

/* Interior code addresses stored in saber_slot_g_callback_table. */
extern u8 func_80171AAC[];
extern u8 func_80171AE4[];
extern u8 func_80171B00[];
extern u8 func_80171B44[];
extern u8 func_80171B54[];
extern u8 func_80171B80[];
extern u8 func_80173020[];
extern u8 func_80173070[];
extern u8 func_80173158[];
extern u8 func_801731D0[];
extern u8 func_8017329C[];
extern u8 func_801732E8[];
extern u8 func_801732F0[];
extern u8 func_801732F8[];
extern u8 func_8017333C[];
extern u8 func_80173344[];
extern u8 func_8017334C[];
extern u8 func_801734CC[];
extern u8 func_80173744[];
extern u8 func_801737CC[];

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Linked copy of initialize_actor_facing_sprite. */
void func_8016C698(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* Item effect update and its entry in the item use image. */
struct MovingPosition;
void update_saber_effect_depth_and_lifetime(SelectedItemActionEffectBody *body, struct MovingPosition *position,
                                            SpriteFrameState *sprite);
/* Node body of the fading sprite effect: it moves toward x by an accelerating step and dims its color as scale falls. */
typedef struct {
    u8 color[3];
    u8 pad_03;
    SpriteColor out; /* the dimmed shade, copied whole to saved_out */
    s32 saved_out;
    u8 pad_0C[0x26];
    s16 scale;
    u8 pad_34[0x2];
    s16 x;
    u8 pad_38[0x8];
    s32 pos[3];
    s32 vel[3];
} FadingApproachEffectBody;

void D_80171020(SelectedItemActionEffectBody *effect, struct MovingPosition *position, SpriteFrameState *sprite);

#include "shared/object_node.h"
void create_returning_sprite_effect(ObjectNodeHeader *origin, s16 effect_id, s32 effect_value, s16 duration, s32 offset_x, s32 offset_y, s32 offset_z);
/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum SaberState {
    SABER_STATE_DIRECTIONAL_ATTACK = 0x17, /* attack in the facing direction */
};

#endif
