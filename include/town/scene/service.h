#ifndef TOWN_SCENE_SERVICE_H
#define TOWN_SCENE_SERVICE_H
#include "common.h"

void save_player_value_and_run_service_44(void);
void build_land_building_from_saved_values(void);

s32 call_scene_service_54_2(void);
s32 call_scene_service_238_f_201(void);
s32 run_scene_service_26c_with_state(void);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
void run_service_callback_1(s32 unused_value, s32 unused_context);

void call_scene_service_2f4_fixed(void);

extern u8 sbs11_pad29_service_record[];

extern u8 square_scene_service_050_record[];

s32 get_item_buy_money_from_scene_record(void);

void call_service_2cc_with_zero(void);

extern u8 D_80017AD0;
extern u8 D_80018348[];
extern u8 town_overlay_map_change_input[];

typedef struct TownServiceSlot2D8 {
    u8 pad_000[0x2D8];
    int (*callback_2D8)();
} TownServiceSlot2D8;
typedef struct TownServiceSlot2DC {
    u8 pad_000[0x2DC];
    int (*callback_2DC)();
} TownServiceSlot2DC;

extern u8 town_scene_map_change_input[];

#endif
