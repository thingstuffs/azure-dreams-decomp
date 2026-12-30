#ifndef DUNGEON_MONSTER_ASHRA_H
#define DUNGEON_MONSTER_ASHRA_H
struct ActorRecord;
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

struct ActorRecord *spawn_ashra(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void update_ashra_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void complete_actor_jump_to_destination(struct ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                        ActorRecord *actor);
void update_monster_long_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);

/* Frame tables the spawn factory installs: the default set, and the set used
 * when it starts the monster asleep. */
extern u8 ashra_direction_frames[];
extern u8 ashra_sleep_direction_frames[];

#endif
