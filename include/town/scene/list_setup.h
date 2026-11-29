#ifndef TOWN_SCENE_LIST_SETUP_H
#define TOWN_SCENE_LIST_SETUP_H

#include "common.h"
#include "town/scene/collision.h"

struct ObjectPosition;
struct CollisionBounds;
extern struct CollisionBounds common_object_bounds;
extern struct CollisionBounds flat_object_bounds;

typedef struct TownSceneListNode {
    struct TownSceneListNode *prev;
    struct TownSceneListNode *next;
    struct ObjectPosition *position;
    struct CollisionBounds *bounds;
    u8 pad_10[4];
    s8 mode;
    s8 active;
} TownSceneListNode;

s32 prepend_scene_list_node(SceneCollider *node);
void init_scene_list_node(void *record, struct ObjectPosition *position, struct CollisionBounds *bounds);
void init_scene_node_mode_1(void *record, struct ObjectPosition *position, void *bounds);
void init_scene_node_mode_2(void *record, struct ObjectPosition *position, struct CollisionBounds *bounds);

#endif
