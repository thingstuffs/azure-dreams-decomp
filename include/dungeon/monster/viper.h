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
void start_actor_hit_reaction(ActorRecord *work, ObjectPosition *part_a, SpriteFrameState *part_b, ActorRecord *actor);
void update_path_with_alternate_directions(ActorRecord *move_ctx_in, ObjectPosition *action_ctx, SpriteFrameState *position_in, ActorRecord *actor_in);

#endif
