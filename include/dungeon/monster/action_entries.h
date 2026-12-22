#ifndef DUNGEON_MONSTER_ACTION_ENTRIES_H
#define DUNGEON_MONSTER_ACTION_ENTRIES_H

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Action handlers called from more than one monster family. */
void choose_arachne_move(struct ActorRecord *move_data, struct ObjectPosition *context, struct SpriteFrameState *position_data, struct ActorRecord *actor_data);
void choose_griffon_move(struct ActorRecord *move_data, struct ObjectPosition *context, struct SpriteFrameState *position_data, struct ActorRecord *actor_data);
void begin_flame_attack(struct ActorRecord *action_state, struct ObjectPosition *context, struct SpriteFrameState *sprite, struct ActorRecord *actor);
void advance_clown_cd_cue_effect(struct ActorRecord *state, struct ObjectPosition *position, struct SpriteFrameState *actor, struct ActorRecord *model);

/* The monster action modules import clear_slots_of_type under this name. */
void func_80042B68(struct ActorRecord *owner, signed char match_type);

#endif
