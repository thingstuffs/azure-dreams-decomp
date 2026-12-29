#ifndef MODULES_TOWN_OVL_3FE0D0_P00_H
#define MODULES_TOWN_OVL_3FE0D0_P00_H
#include "common.h"
#include "town/scene/service.h"
struct SceneObjectSet;
#include "shared/record_ptrs.h"
#include "shared/town_event_state.h"
#include "shared/town_pointees.h"
#include "shared/town_root.h"

#include "town/scene/dispatch_town_callback_fallback_g00763.h"
typedef void (*TownCall)(s32, s32);
extern struct SceneObjectSet *birth_active_sets; /* each step of the scene start chain stores its object sets here */

#include "town/data.h"

extern u8 birth_rain_step_default_script[];
extern u8 birth_active_position_default_script[];
#include "town/scene/event_buffer_data.h"
/* Placed copy of clear_script_flag_bit. */
void func_800175E0(s32 bit_index);
s32 town_scene_return_zero(void);
void run_entry_callback_or_default(s32 value0, s32 value1);
void install_entry_tables_and_next_step(s32 unused_a, s32 unused_b);
void set_script_flag_sbs07_pad22(void);
s32 process_first_choice(struct SceneObjectSet *set, s32 entry_index);
void install_birth_floor_script_and_rain_step(void);
void start_fast_town_sequence_fade(void);
void begin_town_rain_step(void);
s32 clear_sbs34_pad15_and_process_entry(struct SceneObjectSet *set, s32 entry_index);
#include "town/scene/motion.h"

void set_camera_chase_fix_to_birth_target(void);
void reset_camera_chase_fix(void);
void play_town_sound_1705(void);
void play_town_sound_1706(void);
void play_town_sound_1700(void);
void start_town_movie3(void);
s32 forward_selected_entry_values(struct SceneObjectSet *row, s32 entry_index);
void load_scene_sound_sequence(void);

#endif
