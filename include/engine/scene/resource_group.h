#ifndef ENGINE_SCENE_RESOURCE_GROUP_H
#define ENGINE_SCENE_RESOURCE_GROUP_H

#include "engine/scene/command_words.h"
#include "shared/runtime_dispatch.h"

/* Indexed by the dispatch record's mode. The loader installs update and
 * splits the packed read descriptor according to the group's block count. */
typedef struct SceneResourceGroup {
    SceneUpdateCallback update;
    CdReadCommand *read_descriptor;
} SceneResourceGroup;

extern SceneResourceGroup scene_resource_group_records[];

#endif
