#ifndef TOWN_SCENE_LIST_SETUP_H
#define TOWN_SCENE_LIST_SETUP_H

#include "common.h"
#include "shared/town_object.h"
#include "town/scene/collision.h"
#include "town/map/variant_data.h"

/* Each loader installs a list of spawn entries at owner +0x10 and replaces the index in callback.word by the word
 * that its own table has for it, up to the entry with flags 0x80. The program that loads these scenes owns the record. */
typedef struct TownSceneListOwner {
    /* PAD: Bytes 0x00-0x0F keep the layout. The loaders use the list alone; what stands before it is not known. */
    u8 pad_00[0x10];
    TownSpawnEntry *rows;
} TownSceneListOwner;

struct ObjectPosition;
struct CollisionBounds;
extern struct CollisionBounds common_object_bounds;
extern struct CollisionBounds flat_object_bounds;

/* The append helper uses the same ring and sentinel as prepend. */
typedef SceneCollider TownSceneListNode;

void load_record_list_by_index(s32 list_index, s32 argument);
s32 prepend_scene_list_node(SceneCollider *collider);
void init_scene_list_node(struct SceneCollider *collider, struct ObjectPosition *position,
                          struct CollisionBounds *bounds);
void unlink_scene_list_node(SceneCollider *node_record);
void init_scene_collider_face_and_stand(struct SceneCollider *collider, struct ObjectPosition *position,
                                        struct CollisionBounds *bounds);

extern u8 devkit_setup_assert_format[];
extern u8 devkit_setup_assert_filename[];
extern TownSpawnEntry devkit_setup_scene_list_rows[];
extern s32 devkit_setup_list_entered_flag;
extern s32 *devkit_setup_row_index_lookup_pointer[];
extern char devkit_indexed_list_assert_format[];
extern char devkit_indexed_list_assert_filename[];
extern TownSpawnEntry *devkit_indexed_scene_row_tables[];
extern s32 devkit_indexed_list_entered_flag;
extern s32 *devkit_indexed_row_index_lookup_pointer[];
extern TownAnimationSource countdown_follow_up_heading_entries[];
extern TownAnimationSource scene_group_9_initial_entries[];
extern TownAnimationSource scene_group_8_initial_entries[];
extern TownAnimationSource offset_target_motion_heading_entries[];
extern TownAnimationSource offset_town_position_heading_entries[];
extern TownAnimationSource scene_group_28_initial_entries[];
extern TownAnimationSource countdown_handler_heading_entries[];
extern TownAnimationSource scene_group_4_initial_entries[];
#endif
