#ifndef ENGINE_SCENE_SCENE_LOAD_H
#define ENGINE_SCENE_SCENE_LOAD_H
#include "common.h"
#include "shared/object_node.h"
/* Scene-load body prefix shared by the load and completion callbacks: create_linked_zukan_task fills it in the
 * task node it allocates and installs start_scene_load_task on that node. */
typedef struct SceneLoadBody {
    ObjectNodeHeader *parent;
    ObjectNodeHeader *task;
    ObjectNodeHeader *catalog_display_node;
    s8 load_status; /* cleared by the creator; load_scene_texture_and_data takes its address as the CD status byte */
    u8 pad_0D[3];
} SceneLoadBody;
void reload_variant_textures_and_finish_task(SceneLoadBody *body);
void load_indexed_resource_package(short table_index);
#endif
