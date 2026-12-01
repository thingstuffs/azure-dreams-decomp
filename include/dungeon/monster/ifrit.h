#ifndef DUNGEON_MONSTER_IFRIT_H
#define DUNGEON_MONSTER_IFRIT_H
struct ActorImpactEffectBody;

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Timer and color delta stored in an Ifrit impact particle body. */
typedef struct ActorImpactEffectBody {
    u8 pad_00[0x96];
    u16 lifetime;
    u8 pad_98[0xC];
    s32 color_step;
} ActorImpactEffectBody;

/* Monster-owned imports; preserve their registered declaration contracts. */
extern u8 ifrit_direction_frames[];



void advance_ifrit_attack_animation(ActorRecord *action, ObjectPosition *actor_id, SpriteFrameState *sprite, ActorRecord *actor);

/* Callback entry points. */
s32 render_linked_textured_strips(u8 *item_data);
void tick_object_motion_and_expire(struct ActorImpactEffectBody *object_data, void *motion_data, SpriteFrameState *work_data);

void update_sleeping_ifrit(ActorRecord *in_action, ObjectPosition *in_context, SpriteFrameState *in_sprite, ActorRecord *in_actor);

void advance_item_use_with_impact_effect(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 D_8017087C[];

extern u8 ifrit_attack_direction_frames[];
extern u8 ifrit_defeat_direction_frames[];
extern u8 ifrit_item_use_direction_frames[];
extern u8 D_80170A58[];
extern u8 D_801740FC[];
extern u8 D_801741A4[];
extern u8 ifrit_action_resume_address[];
extern u8 ifrit_object_callback[];
extern u8 ifrit_object_callback_3[];
extern u8 ifrit_object_callback_4[];
extern u8 ifrit_slot_a_direction_frames[];
extern u8 ifrit_slot_a_sleep_direction_frames[];
extern u8 ifrit_slot_d_direction_frames[];
extern u8 ifrit_slot_d_sleep_direction_frames[];
extern u8 ifrit_slot_f_direction_frames[];
extern u8 ifrit_slot_f_sleep_direction_frames[];

#endif
