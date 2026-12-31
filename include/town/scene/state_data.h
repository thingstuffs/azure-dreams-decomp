#ifndef TOWN_SCENE_STATE_DATA_H
#define TOWN_SCENE_STATE_DATA_H

#include "common.h"
#include "town/scene/position_entry.h"
#include "town/map/variant_data.h"

/* Bank 4CF800 selects the argument to scene service 0x230 with this halfword. */
extern s16 scene_selection_index;

/* The dish the player has ordered, assigned by both lookup and charge selection. */
extern s32 selected_dish_index;

/* A dish of the restaurant. The texts are addresses of script text; the scene readers hand them to the script that asks. */
typedef struct RestaurantDish {
    /* 0x00 */ s32 description; /* told at the first order of the dish */
    /* 0x04 */ s32 order_text; /* repeats the order */
    /* 0x08 */ s32 name; /* 0 for the dishes that no script names */
    /* 0x0C */ s32 bill_lead_in; /* said before the total of the bill; an empty text for every dish */
    /* 0x10 */ s32 price_lead_in; /* said before the price; an empty text for every dish */
    /* 0x14 */ s16 dish_number; /* handed to the script in variable 0; 0x5C are the fried prawns */
    /* 0x16 */ u8 remark_index; /* which of restaurant_dish_remarks the dish earns; tested against 2 */
    /* 0x17 */ u8 unk_17; /* 1 in the last three rows, which name a dish of the menu a second time; nothing reads it */
} RestaurantDish;

extern RestaurantDish restaurant_dishes[19]; /* row 0 is empty */

/* Current scene update state at 0x80019BB0. */
extern s32 scene_update_state;

/* Zero-terminated list of the script flag ids that the town scene entry dispatchers require. */
extern s16 scene_state_required_flags[];

void decrement_entry_counter_if_flag(void);

TownSpawnEntry *set_spawn_callback_and_offsets_by_index(s32 entry_index);

struct SceneObjectSet;
extern struct SceneObjectSet *scene_saved_choice_row;
extern s32 scene_saved_choice_index;

/* The library scene names the middle halfword of its three dependency flag IDs here. */
extern s16 scene_request_flag_id;

/* Linked copy of set_spawn_callback_and_offsets_by_index. */
TownSpawnEntry *set_spawn_callback_and_offsets_by_index_b(s32);
extern ScenePositionEntry scene_state_dispatch_entries[];

/* scene_update_state selects the active check in the unloaded home scene. */
enum HomeUpdateState {
    HOME_UPDATE_RESET = 0, /* Clear the active update and check the egg and progress conditions */
    HOME_UPDATE_CHECK_PROGRESS = 1, /* Check for an enabled entry and a deepest floor of at least twenty */
    HOME_UPDATE_MARK_CHOICE = 2, /* Choose an enabled entry and mark qualifying spawns */
    HOME_UPDATE_VELDIL_CHOICE = 3, /* Fill the choice from an enabled entry or a fallback after meeting Veldil */
    HOME_UPDATE_CHECK_RETURN = 4, /* Check that the first Veldil event flag is set and pad10 is clear */
    HOME_UPDATE_NIKO_MORNING = 5, /* Set Niko’s morning flag and clear the quarrel after F_sero_end */
};

#endif
