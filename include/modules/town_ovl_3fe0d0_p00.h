#ifndef MODULES_TOWN_OVL_3FE0D0_P00_H
#define MODULES_TOWN_OVL_3FE0D0_P00_H
#include "common.h"
#include "town/scene/service.h"
struct TownObjectSet;
#include "shared/record_ptrs.h"
#include "shared/town_event_state.h"
#include "shared/town_pointees.h"
#include "shared/town_root.h"

#include "town/scene/dispatch_town_callback_fallback_g00763.h" /* CallbackEntry: the eight-byte event_data entries */
typedef void (*SceneCallType2)(void);
/* The scene context pointer slot: each step of the scene start chain stores the address of its data in the
 * first word. */
typedef struct {
    void *_0;
    s32 _4;
    s32 _8;
} PointerRecord;
typedef void (*TownCall)(s32, s32);
extern PointerRecord birth_step_data_slot;

#include "town/data.h"

extern s32 birth_rain_step_default_script;
extern TownResidentPage D_80010000;
extern s32 birth_active_position_default_script;
extern u8 scene_event_data[];
/* Placed copy of clear_script_flag_bit. */
void func_800175E0(s32 bit_index);
s32 dispatch_town_callback_or_fallback(void);
void run_entry_callback_or_default(s32 value0, s32 value1);
void install_entry_tables_and_next_step(s32 unused_a, s32 unused_b);
void set_script_flag_sbs07_pad22(void);
s32 initialize_context_entry_tables_variant_1(struct TownObjectSet *object, s32 entry_index);
void install_floor_event_counter_context(void);
void fade_sequence_audio_fast(void);
void begin_town_rain_step(void);
void clear_sbs34_pad15_and_process_entry(struct TownObjectSet *value, s32 context);
#include "town/scene/motion.h"

void run_scene_service_224(void);
void reset_camera_chase_fix(void);
void play_town_sound_1705(void);
void play_town_sound_1706(void);
void play_town_sound_1700(void);
void start_town_movie3(void);
s32 forward_selected_entry_values(struct TownObjectSet *row, s32 entry_index);
void load_scene_sound_sequence(void);

#endif
