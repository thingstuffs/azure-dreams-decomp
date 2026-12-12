#ifndef TOWN_SCENE_LIST_SETUP_H
#define TOWN_SCENE_LIST_SETUP_H

#include "common.h"
#include "town/scene/collision.h"

/* Each loader installs a list at owner +0x10, then resolves the word
 * at +0x0C until the row tag is 0x80. */
typedef struct TownSceneListRow {
    u8 unk_00;
    u8 tag;
    u8 pad_02[0xA];
    s32 key;
    u8 pad_10[4];
} TownSceneListRow;

typedef struct TownSceneListOwner {
    u8 pad_00[0x10];
    TownSceneListRow *rows;
} TownSceneListOwner;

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
void init_scene_node_mode_2(void *record, struct ObjectPosition *position, struct CollisionBounds *bounds);

extern u8 devkit_setup_assert_format[];
extern u8 devkit_setup_assert_filename[];
extern u8 fixed_record_list_assert_format[];
extern u8 fixed_record_list_assert_filename[];
extern s32 D_00000DA0;
extern TownSceneListRow fixed_record_list_rows[];
extern s32 fixed_record_list_load_guard;
extern s32 *fixed_record_list_index_lookup_pointer[];
extern TownSceneListRow devkit_setup_scene_list_rows[];
extern s32 devkit_setup_list_entered_flag;
extern s32 *devkit_setup_row_index_lookup_pointer[];
extern char devkit_indexed_list_assert_format[];
extern char devkit_indexed_list_assert_filename[];
extern TownSceneListRow *devkit_indexed_scene_row_tables[];
extern s32 devkit_indexed_list_entered_flag;
extern s32 *devkit_indexed_row_index_lookup_pointer[];
extern s32 countdown_follow_up_heading_entries[];
extern s32 scene_group_9_initial_entries[];
extern s32 scene_group_8_initial_entries[];
extern s32 offset_target_motion_heading_entries[];
extern s32 offset_town_position_heading_entries[];
extern s32 scene_group_28_initial_entries[];
extern s32 countdown_handler_heading_entries[];
extern s32 scene_group_4_initial_entries[];
#endif
