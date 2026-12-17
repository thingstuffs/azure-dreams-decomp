#ifndef DUNGEON_EFFECT_SPRITE_NODE_UPDATE_CALLBACKS_H
#define DUNGEON_EFFECT_SPRITE_NODE_UPDATE_CALLBACKS_H

struct ExpandingSpiralBody;
struct ObjectPosition;
struct SpriteFrameState;

void update_object_and_retire_on_flags(void *body, struct ObjectPosition *position,
                                       struct SpriteFrameState *sprite);
void advance_gravity_damped_effect_motion(void *body, struct ObjectPosition *motion,
                                          struct SpriteFrameState *sprite);
void advance_expanding_spiral(struct ExpandingSpiralBody *effect, struct ObjectPosition *position,
                              struct SpriteFrameState *sprite);

#endif
