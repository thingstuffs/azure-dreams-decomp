#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"

#include "town/scene/event/home_responses.h"
#include "town/scene.h"
#include "town/data.h"

extern s32 D_8001E958;
extern u8 D_80021CC0[];

/* Selects a response buffer by request type, refreshing state for the initial request. */
u8 *select_response_buffer(struct TownObjectSet *entry, s32 entry_index, s32 request) {
    u8 *state_page;
    TownEventState **slots;
    const s32 state_index = -(0x16B0 / (s32)sizeof(*slots));
    u8 *response;

    if (request == 0) {
        state_page = (u8 *)0x80020000;
        slots = (TownEventState **)state_page;
        set_ending_event_state();
        if (check_event_value_in_list(slots[state_index]->selected_entry) == 0) {
            slots[state_index]->selected_entry = find_first_enabled_entry_id();
        }
        if (slots[state_index]->selected_entry != 0) {
            D_8001E958 = 1;
            return D_80021CC0;
        }
        return home_ending_event_response;
    }

    if (request == 4) {
        return home_mode_four_response;
    }
    if (request == 5) {
        return scene_mode_response_data;
    }
    if (request != 1) {
        response = resolve_event_response_key(entry, entry_index, request);
    } else {
        response = home_default_event_response;
    }
    return response;
}
