#ifndef TOWN_MENU_POSITION_CALLBACKS_API_H
#define TOWN_MENU_POSITION_CALLBACKS_API_H
#include "town/menu/object.h"
struct LitMeshSprite;
#include "shared/entity.h"
#include "common.h"

/* Door mesh setup by part index and position tracking for linked effects. */
void init_door_mesh_to_follow_heading(DoorDisplayBody *door, ObjectPosition *position,
                                      struct LitMeshSprite *mesh_sprite);

struct TownObjectRecord;
void follow_linked_position_or_retire(struct TownObjectRecord *object, ObjectPosition *position);

extern s32 door_display_mesh_indices[];

#endif
