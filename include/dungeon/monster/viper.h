#ifndef DUNGEON_MONSTER_VIPER_H
#define DUNGEON_MONSTER_VIPER_H

#include "dungeon/monster/viper/effect.h"
#include "shared/sprite_frame_state.h"

void update_viper_swallowed_egg(struct ViperTimedEffectBody *effect, ObjectPosition *position, SpriteFrameState *visual,
                                ActorRecord *unused_actor);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

struct ActorRecord *spawn_viper_slot_d(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void begin_viper_egg_grab(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                          ActorRecord *actor);
void update_path_with_alternate_directions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                           ActorRecord *actor);
void update_thrown_viper(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* ActorRecord.action_state_flags of this monster. */
#define VIPER_EGG_SEEN 0x8000 /* an egg lies in the room; an enemy ahead does not stop it */

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
#define VIPER_STATE_GRAB_EGG 0x17 /* take the item on the tile ahead if it is an egg; no bite and no poison */

#endif
