#include "town/minigame/dispatch.h"
#include "town/minigame.h"
#include "common.h"
#include "engine/object.h"
#include "engine/cd_commands.h"
#include "town/map/door.h"
/* Starts town minigames, runs their resource setup, and dispatches table-selected map operations. */


/* Initialize minigame_module_read_descriptor with selector 6 and run the follow-up setup. */
void load_minigame_module(void) {
    Control_CD(CdlReadN, &minigame_module_read_descriptor, 0);
    drain_cd_command_queue();
}

/* start_mogura_func: initialize the mogura activity and reset its four control values. */
s32 start_mogura_func(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    load_minigame_module();
    return initialize_mole_minigame(0, 0, 0, 0);
}


/* Run start_tako_func initialization and reset the four control values. */
s32 start_tako_func(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    load_minigame_module();
    return initialize_tako_minigame(0, 0, 0, 0);
}


/* Loads the minigame module and initializes the snowball game with four zero arguments. */
s32 scr_func_sn_ball(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    load_minigame_module();
    return initialize_snowball_minigame(0, 0, 0, 0);
}


/* start_gym_func: Prepare and start the gym event. */
void start_gym_func(void) {
    load_minigame_module();
    initialize_gym_minigame(0, 0, 0, 0);
}

/* Pass the keima resource to handler 6 and finalize the operation. */
void load_race_track_resource(void) {
    Control_CD(CdlReadN, &race_track_module_read_descriptor, 0);
    drain_cd_command_queue();
}


/* start_keima_func: Prepare and start the keima event. */
void start_keima_func(void) {
    load_race_track_resource();
    func_80020300(0, 0, 0, 0);
}


/* start_keima2_func: Prepare and start the second keima event. */
void start_keima2_func(void) {
    load_race_track_resource();
    initialize_race_track_interface(0, 0, 0, 0);
}

/* Pass the town resource to handler 6 and finalize the operation. */
void load_town_resource(void) {
    Control_CD(CdlReadN, &casino_module_read_descriptor, 0);
    drain_cd_command_queue();
}

/* Run the two handlers for town script call 100. */
void scr_func_sn_casino(void) {
    load_town_resource();
    initialize_casino_minigame();
}


/* Loads the town resource and creates the slot machine display objects. */
void scr_func_sn_casino_slot(void) {
    load_town_resource();
    create_minigame_display_objects();
}

typedef struct InputRecord InputRecord;


/* change_map_of: Change the map using the selected table entry. */
s32 change_map_of(s32 map_index, s32 unused_1, s32 unused_2, s32 unused_3) {
    change_map(scripted_map_change_inputs[map_index]);
    return 0;
}


/* Dispatches each table pair's second value according to the test of its first value. */

void sync_resident_flag_pairs(void) {
    s16 *test_id;
    s16 *target_id;

    test_id = resident_flag_sync_pairs;
    if (*test_id != -1) {
        s32 sentinel = -1;
        target_id = test_id + 1;
        do {
            if (test_resident_bitmap_bit(*test_id) != 0) {
                set_resident_bitmap_bit(*target_id);
            } else {
                clear_resident_bitmap_bit(*target_id);
            }
            test_id += 2;
            target_id += 2;
        } while (*test_id != sentinel);
    }
}
