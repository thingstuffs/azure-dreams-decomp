#ifndef TOWN_MAP_RESOURCE_H
#define TOWN_MAP_RESOURCE_H
/* Prototypes of the functions defined in src/town/map/resource/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "town/scene/collision.h"

/* create_building_resource_object.c */
void create_building_resource_object(void);

/* load_resource_data.c */
void load_resource_data(void);

/* send_resource_command.c */
void write_town_map_resource_command(s32 entry_index);

/* town_sd_se_load_init.c */
void town_sd_se_load_init(void);

/* town_sdall_reserve.c */
void town_sdall_reserve(s16 effect_id, s16 sound_id, s16 sequence_effect, s16 sequence_id);

/* town_se_reserve.c */
void town_se_reserve(s16 effect_id, s16 sound_id);

/* town_seq_reserve.c */
void town_seq_reserve(s16 sequence_effect, s16 sequence_id);

/* write_resource_command.c */
void write_resource_command(s32 value, s32 code);

#include "town/map/state_data.h"

extern u32 town_map_resource_load_descriptor[2];

extern u8 *yorozu_item_record_table_ptr[];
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
