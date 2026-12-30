#ifndef DUNGEON_MONSTER_SPRITE_CALLBACKS_H
#define DUNGEON_MONSTER_SPRITE_CALLBACKS_H

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Grineut and Griffon install this update on the effect that they attach: it removes the sprite once its animation has
 * finished. */
void advance_sprite_removing_when_flagged(struct ActorRecord *body, struct ObjectPosition *unused_position,
                                          struct SpriteFrameState *sprite);

#endif
