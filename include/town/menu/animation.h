#ifndef TOWN_MENU_ANIMATION_H
#define TOWN_MENU_ANIMATION_H
#include "town/person/object.h"
/* Prototypes of the functions defined in src/town/menu/animation/. */

#include "common.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "shared/town_object.h"

struct MenuAnimationPhaseObject;
struct SpriteFrameState;
struct DoorTransitionEffect;

s32 animate_spinning_shrinking_object(struct DoorTransitionEffect *effect, const struct ObjectPosition *position,
                                      struct SpriteFrameState *unused_sprite);

/* layout_catalog_frame.c */
void layout_catalog_frame(void);

/* An object node (the pooled node of a town object, header first): the recorded runs load a node pointer from
 * it, and update_animation_phase_and_frame reads the handler of that node's body. */
extern struct ObjectNodeHeader *town_menu_watched_actor;

#endif
