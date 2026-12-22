#ifndef DUNGEON_MONSTER_MANDARA_H
#define DUNGEON_MONSTER_MANDARA_H

#include "common.h"
#include "sdk/libgpu_types.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Monster-owned imports; preserve their registered declaration contracts. */
extern u8 mandara_direction_frames[];

/* Texture dimensions read by the wavy strip renderer. */
typedef struct MandaraStripMaterial {
    u8 pad_00[4];
    u8 texture_width;
    u8 pad_05;
    s16 texture_height;
} __attribute__((packed)) MandaraStripMaterial;

/* Lifetime and placement for the wavy strips drawn during the spell. */
typedef struct MandaraWavyStripBody {
    /* PAD: Bytes 0x00-0x95, 0x98-0xA1, 0xAA-0xAB keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x96];
    s16 ticks_remaining;
    u8 pad_98[0xA];
    SVECTOR position; /* where the strips stand */
    u8 pad_AA[2];
    u32 color;
} MandaraWavyStripBody;

/* Both 0x312 particle creators clear this byte after setting up the sprite.
 * retire_finished_sprite_effect needs only the sprite and the node flags. */
typedef struct MandaraParticleBody {
    u8 pad_00[0x9A];
    u8 unk_9A;
} MandaraParticleBody;

void advance_actor_action_animation_to_completion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *actor);

void fade_remove_entity_and_update_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *visual_data, ActorRecord *entity);

void update_mandara_behavior(ActorRecord *self_object, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);

/* Callback entry points. */
s32 draw_layered_wavy_object_strips(MandaraWavyStripBody *object_data, ObjectPosition *unused_position, SpriteFrameState *sprite);
void fade_out_timed_effect(MandaraWavyStripBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* Animation counters and the image buffer consumed by StoreImage. */
typedef struct MandaraEntryEffectBody {
    /* PAD: Bytes 0x00-0x95, 0x98-0x9D keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x96];
    u16 frame;
    u8 pad_98[0x6];
    s16 mode;
    RECT source_rect;
    s16 duration;
} MandaraEntryEffectBody;

void blend_animation_palette_and_complete(MandaraEntryEffectBody *effect);

void advance_action_through_recovery(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor);
void *create_mandara_actor_with_parts(s32 spawn_flags, s16 pos_x, s16 pos_y, s16 part_a_value);
#include "dungeon/monster/mandara/spawn_api_slot_c.h"
#include "dungeon/monster/mandara/spawn_api_slot_d.h"
void *spawn_mandara_slot_a(s16 spawn_flags, s16 tile_x, s16 tile_y, s32 heading);

void *create_mandara_actor(s16 mode, s32 value1, s16 value2, s16 value3);

void D_80158B40(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
void D_8015EB40(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
void D_8016AB40(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

extern u8 dungeon_mandara_merry_dance_tail_message[];
extern u8 mandara_attack_direction_frames[];
extern u8 mandara_defeat_direction_frames[];
extern u8 mandara_hop_direction_frames[];
extern u8 mandara_landing_direction_frames[];
extern u8 func_80175258[];
extern u8 func_80175298[];
void mandara_action_resume_address(ActorRecord *body, ObjectPosition *position,
                                   struct SpriteFrameState *sprite, ActorRecord *actor);
extern u8 mandara_hurt_direction_frames[];
void mandara_object_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void mandara_slot_c_action_resume_address(ActorRecord *body, ObjectPosition *position,
                                          struct SpriteFrameState *sprite, ActorRecord *actor);
extern u8 mandara_slot_c_direction_frames[];
extern u8 mandara_slot_c_sleep_direction_frames[];
void mandara_slot_d_action_resume_address(ActorRecord *body, ObjectPosition *position,
                                          struct SpriteFrameState *sprite, ActorRecord *actor);
extern u8 mandara_slot_d_direction_frames[];
extern u8 mandara_slot_d_sleep_direction_frames[];
void mandara_slot_f_action_resume_address(ActorRecord *body, ObjectPosition *position,
                                          struct SpriteFrameState *sprite, ActorRecord *actor);
extern u8 mandara_slot_f_direction_frames[];
extern u8 mandara_slot_f_sleep_direction_frames[];
extern u8 mandara_spell_direction_frames[];

s32 validate_transition_and_update_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void reset_action_and_select_facing_animation(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* update_mandara_behavior at 0x8014CF6C. */
void update_creature_action_and_animation(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum MandaraState {
    MANDARA_STATE_CONFUSION_DANCE = 0x17, /* spinning dance that can confuse */
};

#endif
