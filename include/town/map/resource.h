#ifndef TOWN_MAP_RESOURCE_H
#define TOWN_MAP_RESOURCE_H
/* Prototypes of the functions defined in src/town/map/resource/. */

#include "common.h"
#include "engine/scene/command_words.h"
#include "town/scene/collision.h"

/* create_building_resource_object.c */
void create_building_texture_animator(void);

/* load_resource_data.c */
void load_resource_data(void);

#include "town/map/town_map_calls.h"

/* town_sd_se_load_init.c */
void town_sd_se_load_init(void);

/* town_sdall_reserve.c */
void town_sdall_reserve(s16 effect_bank, s16 sound_command, s16 stream_index, s16 sequence_command);

/* town_se_reserve.c */
void town_se_reserve(s16 effect_bank, s16 sound_command);

/* town_seq_reserve.c */
void town_seq_reserve(s16 stream_index, s16 sequence_command);


#include "town/map/state_data.h"

extern CdReadCommand town_map_resource_load_descriptor;

extern struct ItemRecord *yorozu_item_record_table_ptr[];
extern s32 yorozu_cycling_prop_mesh_pairs[][2];
extern s32 yorozu_paired_prop_meshes[][2];
extern s32 yorozu_multi_part_prop_meshes[];
typedef struct YorozuPoseSources {
    struct SpriteSourceEntry *entries[9];
} YorozuPoseSources;

extern const YorozuPoseSources yorozu_pose_sprite_sources;
extern struct SpriteSourceEntry *yorozu_prop_sprite_sources[];
extern struct SpriteSourceEntry *yorozu_toggle_prop_sprite_sources[][2];
extern s8 yorozu_prop_bounds_indices[];
extern CollisionBounds yorozu_prop_collision_bounds[];
extern u8 yorozu_prop_name_buffers[];
#endif
