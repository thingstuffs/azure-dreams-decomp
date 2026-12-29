#ifndef TOWN_SCENE_SERVICE_H
#define TOWN_SCENE_SERVICE_H
#include "common.h"

void set_no_change_seq(void);
void save_selected_lot_and_close_town_map(void);
void build_land_building_from_saved_values(void);

/* The script invokes these services for building, sound and camera changes. */
void build_hospital_on_hospital_lot(void);
void play_sound_with_bit_1000(s32 code);
void start_slow_event08_and_09_sequence_fade(void);
void play_town_sound_1704(void);
void start_slow_town_sequence_fade(void);
void set_camera_chase(void);
void reset_tcame_chase_fix_services(void);
void reset_town_camera_chase(void);
void change_map_to_second_house_from_home(void);
void change_map_to_second_house_from_bar(void);
void set_event09_camera_brightness_3(void);

s32 get_random_zero_or_one(void);
s32 load_bar_sound_sequence_f_201(void);
s32 compare_player_name_with_default(void);

/* Scene resource requests, map transitions and item pricing. */
void reserve_town_character_1(void);

void reserve_no_town_sound_command(void);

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
