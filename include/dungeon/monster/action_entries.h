#ifndef DUNGEON_MONSTER_ACTION_ENTRIES_H
#define DUNGEON_MONSTER_ACTION_ENTRIES_H

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Moves and attacks that more than one monster family calls, and the Clown's replacement. */
void choose_arachne_move(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite,
                         struct ActorRecord *actor);
void choose_griffon_move(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite,
                         struct ActorRecord *actor);
short try_monster_attack(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite,
                         struct ActorRecord *actor);
void begin_monster_attack(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite,
                          struct ActorRecord *actor);
void begin_monster_attack_without_gravity(struct ActorRecord *body, struct ObjectPosition *position,
                                          struct SpriteFrameState *sprite, struct ActorRecord *actor);
void begin_monster_hop_to_tile(struct ActorRecord *body, struct ObjectPosition *position,
                               struct SpriteFrameState *sprite, struct ActorRecord *actor);
void update_clown_replacement(struct ActorRecord *body, struct ObjectPosition *position,
                              struct SpriteFrameState *sprite, struct ActorRecord *actor);

void func_80042B68(struct ActorRecord *owner, signed char match_type);

#endif
