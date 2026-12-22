#ifndef DUNGEON_MONSTER_VIPER_H
#define DUNGEON_MONSTER_VIPER_H

#include "dungeon/monster/viper/effect.h"
#include "shared/sprite_frame_state.h"

void update_timed_effect_size_and_position(struct ViperTimedEffectBody *effect, ObjectPosition *position, SpriteFrameState *visual, ActorRecord *unused_actor);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
void D_8015EA68(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void D_80170A68(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

void *spawn_viper_slot_d(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 part_value);
void start_actor_hit_reaction(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *part_b, ActorRecord *actor);
void update_path_with_alternate_directions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum ViperState {
    VIPER_STATE_GRAB_ITEM = 0x17, /* grab an item */
};

#endif
