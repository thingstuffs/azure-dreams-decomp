#ifndef DUNGEON_MONSTER_DREAMIN_H
#define DUNGEON_MONSTER_DREAMIN_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Monster-owned imports; preserve their registered declaration contracts. */
extern u8 dreamin_direction_frames[];



s16 try_dreamin_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void damp_dreamin_motion_and_recenter(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);

struct ActorRecord *damp_effect_motion_and_fade_sprite(s16 init_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *move_and_fade_effect_sprite(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_dreamin_slot_b(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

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

struct ActorRecord *spawn_dreamin_in_slot_f(s16 init_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void begin_dreamin_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

struct ActorRecord *move_expand_and_fade_effect_sprite(s16 spawn_flags, s16 spawn_x, s16 spawn_y, s16 initial_value);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

void dispatch_dreamin_actions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void begin_dreamin_directional_animation(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);

/* ActorRecord.action_state_flags of this monster. */
#define DREAMIN_HYPNOSIS_CHOSEN 0x8000 /* the next attack is DREAMIN_STATE_HYPNOSIS */

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum DreaminState {
    DREAMIN_STATE_HYPNOSIS = 0x17, /* hypnosis attack that can put the target to sleep */
};


#endif
