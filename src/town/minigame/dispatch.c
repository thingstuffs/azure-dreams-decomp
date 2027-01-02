#include "town/minigame/dispatch.h"
#include "town/minigame.h"
#include "town/minigame/keima.h"
#include "common.h"
#include "engine/object.h"
#include "engine/cd_commands.h"
#include "town/map/door/entry_and_transitions.h"
/* Starts town minigames, runs their resource setup, and dispatches table-selected map operations. */

/* Load the minigame module from CD. */
void load_minigame_module(void) {
    Control_CD(CdlReadN, &minigame_module_read_descriptor, NULL);
    drain_cd_command_queue();
}

/* start_mogura_func: load the minigame module and start the mole game. */
s32 start_mogura_func(void) {
    load_minigame_module();
    return create_mole_minigame(0, 0, 0, 0);
}

/* start_tako_func: load the minigame module and set up the Tako game. */
s32 start_tako_func(void) {
    load_minigame_module();
    return create_tako_minigame(0, 0, 0, 0);
}

/* Loads the minigame module and initializes the snowball game with four zero arguments. */
s32 scr_func_sn_ball(void) {
    load_minigame_module();
    return create_snowball_minigame(0, 0, 0, 0);
}

/* Load the minigame module and initialize the gym game with four zero arguments. */
void start_gym_func(void) {
    load_minigame_module();
    create_gym_minigame(0, 0, 0, 0);
}

/* Queue the race track module read and wait for the CD queue to empty. */
void load_race_track_resource(void) {
    Control_CD(CdlReadN, &race_track_module_read_descriptor, NULL);
    drain_cd_command_queue();
}

/* Load the race track module and call func_80020300 with four zero arguments. */
void start_keima_func(void) {
    load_race_track_resource();
    func_80020300(0, 0, 0, 0);
}

/* Load the race track module and start the timed race with four zero arguments. */
void start_keima2_func(void) {
    load_race_track_resource();
    start_race_track_minigame(0, 0, 0, 0);
}

/* Reads the casino module from CD and waits until it is there. */
void load_casino_module(void) {
    Control_CD(CdlReadN, &casino_module_read_descriptor, NULL);
    drain_cd_command_queue();
}

/* Run the two handlers for town script call 100. */
void scr_func_sn_casino(void) {
    load_casino_module();
    create_casino_minigame();
}

/* Load the casino module from CD and create the slot machine display objects. Its member of TownServiceTable returns an
 * int, because the caller was compiled so; the routine sets no result. */
void scr_func_sn_casino_slot(void) {
    load_casino_module();
    create_slot_machine_objects();
}

typedef struct InputRecord InputRecord;

/* change_map_of: Change the map using the selected table entry. */
s32 change_map_of(s32 map_index) {
    change_map(scripted_map_change_inputs[map_index]);
    return 0;
}

/* For each pair up to the -1 terminator, set the second flag if the first is set and clear it otherwise. */

/* Each resident_flag_sync_pairs record copies one resident bit to another. */
enum ResidentSyncPair {
    RESIDENT_SYNC_END = -1, /* Stop before treating the terminator as another source bit */
    RESIDENT_SYNC_DESTINATION = 1, /* Set or clear this destination bit to match the source */
};

void sync_resident_flag_pairs(void) {
    s16 *test_id;

    test_id = resident_flag_sync_pairs;
    if (*test_id != RESIDENT_SYNC_END) {
        s32 sentinel = RESIDENT_SYNC_END;
        do {
            if (test_resident_bitmap_bit(*test_id) != 0) {
                set_resident_bitmap_bit(test_id[RESIDENT_SYNC_DESTINATION]);
            } else {
                clear_resident_bitmap_bit(test_id[RESIDENT_SYNC_DESTINATION]);
            }
            test_id += 2;
        } while (*test_id != sentinel);
    }
}
