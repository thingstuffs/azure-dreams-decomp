#ifndef TOWN_MAP_RESOURCE_H
#define TOWN_MAP_RESOURCE_H
/* Prototypes of the functions defined in src/town/map/resource/ (one true prototype each; maintained by tools/headers). */

#include "common.h"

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
void write_resource_command(s32 value, s8 code);

extern u8 town_resource_command[];

extern u32 D_800D1B64[2];

extern u8 *D_80073600[];
extern s32 D_800D2134[][2];
extern s32 D_800D214C[][2];
extern s32 D_800D215C[];
extern s32 D_800D21B4[];
extern s8 D_800D2238[];
extern u8 D_800D225C[];
extern u8 D_80112070[];
#endif
