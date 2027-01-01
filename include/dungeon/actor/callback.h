#ifndef DUNGEON_ACTOR_CALLBACK_H
#define DUNGEON_ACTOR_CALLBACK_H

/* Actor +0x8C callbacks receive action, motion, sprite and actor context. */

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Movement entry points called by monster action dispatchers. */
void select_zu_movement(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite,
                        struct ActorRecord *actor);
void advance_monster_stored_path(struct ActorRecord *body, struct ObjectPosition *position,
                                 struct SpriteFrameState *sprite, struct ActorRecord *actor);

/* Shared placement of begin_monster_path_step_or_hop and advance_monster_stored_path. */
void func_80172384(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void begin_monster_path_step_or_hop(struct ActorRecord *body, struct ObjectPosition *position,
                                    struct SpriteFrameState *sprite, struct ActorRecord *actor);

#endif
