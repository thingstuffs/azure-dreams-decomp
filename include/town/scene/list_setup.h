#ifndef TOWN_SCENE_LIST_SETUP_H
#define TOWN_SCENE_LIST_SETUP_H

#include "common.h"
#include "town/scene/collision.h"

/* Each loader installs a list at owner +0x10, then resolves the word
 * at +0x0C until the row tag is 0x80. The program that loads these scenes owns both records; only the
 * members named here are read in this source. */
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

/* The append helper uses the same ring and sentinel as prepend. */
typedef SceneCollider TownSceneListNode;

s32 prepend_scene_list_node(SceneCollider *collider);
void init_scene_list_node(struct SceneCollider *collider, struct ObjectPosition *position, struct CollisionBounds *bounds);
void init_scene_node_mode_2(struct SceneCollider *collider, struct ObjectPosition *position, struct CollisionBounds *bounds);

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
extern void *countdown_follow_up_heading_entries[];
extern void *scene_group_9_initial_entries[];
extern void *scene_group_8_initial_entries[];
extern void *offset_target_motion_heading_entries[];
extern void *offset_town_position_heading_entries[];
extern void *scene_group_28_initial_entries[];
extern void *countdown_handler_heading_entries[];
extern void *scene_group_4_initial_entries[];
#endif
