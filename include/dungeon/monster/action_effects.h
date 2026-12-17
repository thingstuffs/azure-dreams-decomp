#ifndef DUNGEON_MONSTER_ACTION_EFFECTS_H
#define DUNGEON_MONSTER_ACTION_EFFECTS_H

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

void advance_actor_state_with_child(struct ActorRecord *actor, struct ObjectPosition *position,
                                    struct SpriteFrameState *sprite, struct ActorRecord *state);
void create_tracked_attachment_sprite(struct ActorRecord *actor, struct ObjectPosition *position,
                                      struct SpriteFrameState *unused_sprite);

#endif
