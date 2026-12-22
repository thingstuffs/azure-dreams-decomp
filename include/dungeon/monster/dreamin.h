#ifndef DUNGEON_MONSTER_DREAMIN_H
#define DUNGEON_MONSTER_DREAMIN_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Monster-owned imports; preserve their registered declaration contracts. */
extern u8 dreamin_direction_frames[];



s32 try_dreamin_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void damp_dreamin_motion_and_recenter(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);

void *damp_effect_motion_and_fade_sprite(s16 init_flags, s16 value_24, s16 value_25, s16 value_0a);
void *move_and_fade_effect_sprite(s16 spawn_flags, s16 grid_x, s16 grid_y, s16 type_id);
void *spawn_dreamin_slot_b(s16 spawn_flags, s16 spawn_x, s16 spawn_y, s16 initial_value);

extern u8 dungeon_dreamin_used_hypnosis_tail_message[];
extern s32 dreamin_slot_f_spawn_frames;
extern u8 dreamin_action_16_direction_frames[9];
extern u8 dreamin_hop_direction_frames[];
extern u8 dreamin_landing_direction_frames[];
extern u8 dreamin_attack_direction_frames[];
extern u8 dreamin_spell_direction_frames[];
extern u8 dreamin_hypnosis_direction_frames[];
void dreamin_object_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void dreamin_slot_f_action_callback(ActorRecord *body, ObjectPosition *position,
                                    struct SpriteFrameState *sprite, ActorRecord *actor);

void *spawn_dreamin_in_slot_f(s16 init_flags, s16 x, s16 y, s16 initial_value);
void begin_dreamin_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void *move_expand_and_fade_effect_sprite(s16 spawn_flags, s16 spawn_x, s16 spawn_y, s16 initial_value);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Linked copy of dispatch_dreamin_actions. */
void func_80152E68(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

void begin_dreamin_directional_animation(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum DreaminState {
    DREAMIN_STATE_HYPNOSIS = 0x17, /* hypnosis attack that can put the target to sleep */
};

#endif
