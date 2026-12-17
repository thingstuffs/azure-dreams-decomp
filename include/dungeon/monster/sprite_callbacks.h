#ifndef DUNGEON_MONSTER_SPRITE_CALLBACKS_H
#define DUNGEON_MONSTER_SPRITE_CALLBACKS_H

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Both spawners install the sprite removal update on the attached effect. */
void griffon_object_callback(struct ActorRecord *record, struct ObjectPosition *position, struct SpriteFrameState *sprite);

#endif
