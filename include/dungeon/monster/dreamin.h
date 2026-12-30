#ifndef DUNGEON_MONSTER_DREAMIN_H
#define DUNGEON_MONSTER_DREAMIN_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Dreamin's default directional frames, restored by the action dispatcher. */
extern u8 dreamin_direction_frames[];

s16 try_dreamin_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_dreamin_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 dungeon_dreamin_used_hypnosis_tail_message[];
extern u8 dreamin_slot_f_direction_frames[];
extern u8 dreamin_action_16_direction_frames[9];
extern u8 dreamin_hop_direction_frames[];
extern u8 dreamin_landing_direction_frames[];
extern u8 dreamin_attack_direction_frames[];
extern u8 dreamin_spell_direction_frames[];
extern u8 dreamin_hypnosis_direction_frames[];
void dreamin_object_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

struct ActorRecord *spawn_dreamin(s16 init_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void begin_dreamin_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

void update_dreamin_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void begin_dreamin_directional_animation(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                         ActorRecord *actor);

/* ActorRecord.action_state_flags of this monster. */
#define DREAMIN_HYPNOSIS_CHOSEN 0x8000 /* the next attack is DREAMIN_STATE_HYPNOSIS */

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
#define DREAMIN_STATE_HYPNOSIS 0x17 /* hypnosis attack that can put the target to sleep */

#endif
