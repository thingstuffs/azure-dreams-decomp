#ifndef TOWN_MENU_STATE_CALLBACKS_API_H
#define TOWN_MENU_STATE_CALLBACKS_API_H
#include "town/menu/object.h"
#include "common.h"

/* Dispatch burst and door callbacks, retiring inactive door parts. */
struct ObjectPosition;
struct LitMeshSprite;
struct RandomizedEffectMotionBody;
struct SpriteFrameState;
void invoke_motion_burst_callback(struct RandomizedEffectMotionBody *body, struct ObjectPosition *position,
                                  struct SpriteFrameState *sprite);
void flag_inactive_object_or_run_callback(DoorDisplayBody *door, struct ObjectPosition *position,
                                          struct LitMeshSprite *mesh);

#endif
