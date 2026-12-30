#ifndef DUNGEON_EFFECT_SPRITE_NODE_UPDATE_CALLBACKS_H
#define DUNGEON_EFFECT_SPRITE_NODE_UPDATE_CALLBACKS_H

struct ExpandingSpiralBody;
struct ObjectPosition;
struct SpriteFrameState;

void raise_sprite_until_animation_finishes(void *body, struct ObjectPosition *position,
                                           struct SpriteFrameState *sprite);

#endif
