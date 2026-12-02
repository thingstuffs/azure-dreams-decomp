#ifndef TOWN_SCENE_LIST_SETUP_H
#define TOWN_SCENE_LIST_SETUP_H

#include "common.h"
#include "town/scene/collision.h"

typedef struct TownSceneListRow {
    u8 tag;
    u8 pad1[0x13];
} TownSceneListRow;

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

extern u8 devkit_setup_assert_format[];
extern u8 devkit_setup_assert_filename[];
extern u8 D_00000730[];
extern u8 D_00000758[];
extern s32 D_00000DA0;
extern u8 D_00000E0C[];
extern s32 D_00000E48;
extern s32 *D_00000E64[];
extern u8 devkit_setup_scene_list_rows[];
extern s32 devkit_setup_list_entered_flag;
extern s32 *devkit_setup_row_index_lookup_pointer[];
extern char D_A0700184[];
extern char D_A07001AC[];
extern s32 D_A0700B28[];
extern s32 D_A0700B30;
extern s32 *D_A0700B4C[];
extern s32 D_800D58CC[];
extern s32 D_800D58E0[];
extern s32 D_800D62BC[];
extern s32 D_800D6DA8[];
extern s32 D_800D6E7C[];
extern s32 D_800D6EFC[];
extern s32 D_800D77B0[];
extern s32 D_800D77B8[];
#endif
