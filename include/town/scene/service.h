#ifndef TOWN_SCENE_SERVICE_H
#define TOWN_SCENE_SERVICE_H
#include "common.h"

void set_no_change_seq(void);
void save_selected_lot_and_close_town_map(void);
void build_land_building_from_saved_values(void);

/* The script invokes these services for building, sound and camera changes. */
void build_fixed_land_building(void);
void call_scene_service_280_with_flag_1000(s32 code);
void start_slow_event08_and_09_sequence_fade(void);
void play_town_sound_1704(void);
void start_slow_town_sequence_fade(void);
void call_scene_service_zero(void);
void reset_tcame_chase_fix_services(void);
void reset_town_camera_chase(void);
void run_scene_service_2dc_zero(void);
void run_service_callback_zero(void);
void run_scene_service_2d8_with_3(void);

s32 call_scene_service_54_2(void);
s32 call_scene_service_238_f_201(void);
s32 run_scene_service_26c_with_state(void);

/* Functions and data declared for other files. */
void run_service_callback_1(void);

void call_scene_service_2f4_fixed(void);

struct InputRecord;
extern struct InputRecord sbs11_pad29_map_change;

extern struct DungeonItemEntry square_scene_sale_item;

s32 get_item_buy_money_from_scene_record(void);

void call_service_2cc_with_zero(void);

struct MotionSource;
extern struct MotionSource vivian_outing_service_270_input;
extern struct InputRecord town_overlay_map_change_input;

extern struct InputRecord town_scene_map_change_input;

#endif
