#ifndef TOWN_SCENE_SERVICE_H
#define TOWN_SCENE_SERVICE_H
#include "common.h"

void set_no_change_seq(s32 unused_0);
void save_player_value_and_run_service_44(void);
void build_land_building_from_saved_values(void);

/* The script invokes these services for building, sound and camera changes. */
void build_fixed_land_building(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void call_scene_service_280_with_flag_1000(s32 code, s32 unused_1, s32 unused_2, s32 unused_3);
void play_event08_and_09_sound_d1(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void play_town_sound_1704(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void play_town_sound_d1(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void call_scene_service_zero(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void reset_tcame_chase_fix_services(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void reset_town_camera_chase(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void run_scene_service_2dc_zero(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void run_service_callback_zero(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void run_scene_service_2d8_with_3(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);

s32 call_scene_service_54_2(void);
s32 call_scene_service_238_f_201(void);
s32 run_scene_service_26c_with_state(void);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
void run_service_callback_1(s32 unused_value, s32 unused_context);

void call_scene_service_2f4_fixed(void);

struct InputRecord;
extern struct InputRecord sbs11_pad29_service_record;

extern u8 square_scene_service_050_record[];

s32 get_item_buy_money_from_scene_record(void);

void call_service_2cc_with_zero(void);

extern u8 D_80017AD0;
extern struct InputRecord town_overlay_map_change_input;

typedef struct SceneCommandWords {
    s32 values[3];
} SceneCommandWords;

extern SceneCommandWords D_80019158;

extern struct InputRecord town_scene_map_change_input;

#endif
