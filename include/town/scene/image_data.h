#ifndef TOWN_SCENE_IMAGE_DATA_H
#define TOWN_SCENE_IMAGE_DATA_H

/* Initialized data that stands in three scene images beside their code. A loaded scene is one block of memory, so its
 * tables lie one behind the other, and the variables of the scene lie between them. */
#include "common.h"
#include "engine/scene/command_words.h"
#include "shared/town_scene_image.h"
#include "slus/map_state.h"
#include "town/map/variant_data.h"
#include "town/scene/object.h"
#include "town/scene/position_entry.h"

/* A command to read a scene file from the development host: no sectors, and a path in place of the disc location. */
typedef struct SceneFileCommand {
    u32 destination;
    const char *path;
} SceneFileCommand;

/* What the small scenes 14 and 22 begin their data with. */
typedef struct SmallSceneData {
    /* 0x00 */ TownSpawnEntry no_entries; /* the end entry of a list alone, as is no_more_entries */
    /* 0x14 */ s32 unk_14; /* never accessed */
    /* 0x18 */ u8 shared_response[4]; /* get_scene_shared_buffer_ab returns it */
    /* 0x1C */ TownSpawnEntry no_more_entries;
    /* 0x30 */ u8 exit_response[8];
    /* 0x38 */ s16 exit_required_flags[2]; /* ends at once: no flag is required */
    /* 0x3C */ SceneFileCommand exit_scene_file; /* the descriptor of the exit's InputRecord */
} SmallSceneData;

/* What a small scene fills while it runs. */
typedef struct SmallSceneVariables {
    /* 0x000 */ FlagPairObjectSet *active_object_sets;
    /* 0x004 */ s32 unk_004; /* never accessed; a leftover value in one of the images */
    /* 0x008 */ TownSpawnEntry records[16]; /* build_flag_pair_object_set_and_select_lists fills them */
    /* 0x148 */ TownSelectionBuffer selection;
    /* 0x1C8 */ s32 cd_header_offset_base; /* get_or_init_masked_entry counts the bytes of a CD header from here */
} SmallSceneVariables;

/* The small scene 14. The file's data runs on into the next scene image, whose two entry records are its last words. */
typedef struct SmallScene14Data {
    /* 0x000 */ SmallSceneData start;
    /* 0x044 */ SmallSceneVariables variables;
    /* 0x210 */ TownSpawnEntry spawn_entries[4]; /* the cache buffer of the running scene begins here as well */
    /* 0x260 */ u8 pad_260[0xE0]; /* zero to the end of the image and in the root pointer of the next */
    /* 0x340 */ TownSceneEntry next_image_entry_records[2];
} SmallScene14Data;

/* The small scene 22. */
typedef struct SmallScene22Data {
    /* 0x000 */ SmallSceneData start;
    /* 0x044 */ s32 unk_044; /* never accessed */
    /* 0x048 */ SmallSceneVariables variables;
    /* 0x214 */ s16 repeat_flag_ids[2]; /* the cache buffer of the running scene begins here as well */
    /* 0x218 */ TownSpawnEntry spawn_entries[3];
    /* 0x254 */ u8 pad_254[0xEC]; /* zero to the end of the image */
} SmallScene22Data;

/* Room 0x1D of area 0xB. */
typedef struct RoomSceneData {
    /* 0x000 */ s16 repeat_flag_ids[2];
    /* 0x004 */ s32 unk_004; /* never accessed */
    /* 0x008 */ TownFlagDependency flag_dependencies[1];
    /* 0x010 */ ScenePositionEntry position_entries[1]; /* apply_selected_scene_entry looks the exit up here */
    /* 0x018 */ SceneChoice choices[1];
    /* 0x028 */ SceneObjectSet object_sets[3];
    /* 0x07C */ struct InputRecord exit_map_change;
    /* 0x090 */ CdReadDescriptor cd_header;
    /* 0x098 */ TownSpawnEntry no_entries;
    /* 0x0AC */ s32 unk_0AC; /* never accessed */
    /* 0x0B0 */ u8 shared_response[4]; /* get_scene_entry_buffer_n returns it */
    /* 0x0B4 */ TownSpawnEntry no_more_entries;
    /* 0x0C8 */ u8 exit_response[8];
    /* 0x0D0 */ s16 exit_required_flags[2]; /* ends at once: no flag is required */
    /* 0x0D4 */ CdReadCommand exit_scene_file;
    /* 0x0DC */ SceneObjectSet *active_object_sets;
    /* 0x0E0 */ s32 current_entry_value; /* set_scene_entry_value_j stores it */
    /* 0x0E4 */ s32 rescan_requested; /* set_scene_entry_flag_t sets it */
    /* 0x0E8 */ s32 unk_0E8; /* never accessed; a leftover value */
    /* 0x0EC */ TownSpawnEntry records[20]; /* build_object_set_and_select_lists fills them */
    /* 0x27C */ TownSelectionBuffer selection;
    /* 0x2FC */ s32 unk_2FC; /* never accessed */
    /* 0x300 */ s8 cd_header_offset_base[4]; /* find_masked_record_and_initialize counts the bytes of a CD header from here */
    /* 0x304 */ s32 cache_start; /* the cache buffer of the running scene begins here, over the entries that follow */
    /* 0x308 */ TownSpawnEntry spawn_entries[6]; /* the exit door, four objects and the end */
    /* 0x380 */ TownSpawnEntry choice_entries[2]; /* the lists of the choice, both empty */
    /* 0x3A8 */ u8 pad_3A8[0xB4]; /* zero to the end of the image */
} RoomSceneData;

#endif
