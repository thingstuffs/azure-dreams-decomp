#ifndef SHARED_TOWN_EVENT_STATE_H
#define SHARED_TOWN_EVENT_STATE_H

/* Town event selection and dispatch bytes reached through town_event_state.
 * select_next_event_state chooses the event mode and entry; start_dispatch_event starts dispatch. */
typedef struct TownEventState {
    /* 0x00 */ unsigned char event_phase;
    /* 0x01 */ unsigned char dispatchState; /* dispatch phase: 0 select/start, 1 pending dispatch, 2 dispatched */
    /* 0x02 */ unsigned char entry_index; /* cycling entry-list index; 0xFF is the initial sentinel, read as -1 */
    /* 0x03 */ unsigned char saved_entry; /* saved enabled-entry id, reused by the event selection modes */
    /* 0x04 */ unsigned char selected_entry; /* current selected entry id; zero means no selected entry */
    /* 0x05 */ unsigned char selection_mode; /* event selection mode, used to choose data tables and command result builders */
    /* 0x06 */ unsigned char response_latch; /* response-table latch; first lookup sets it and later lookups use the alternate table */
} TownEventState;

/* TownEventState.selection_mode selects the home event, spawns and sequence. */
enum HomeEventMode {
    HOME_EVENT_DEFAULT = 0, /* Reset the selection or use the default three-spawn scene */
    HOME_EVENT_NO_SELECTION = 1, /* Build the home scene without choosing an enabled entry */
    HOME_EVENT_SELECTED = 2, /* Use an enabled entry to choose the spawns and response */
    HOME_EVENT_VELDIL_FIRST = 3, /* Use the saved entry for the first home event after meeting Veldil */
    HOME_EVENT_VELDIL_FIRST_EMPTY = 4, /* Play the first Veldil home event without a saved entry */
    HOME_EVENT_RETURN_SUCCESS = 5, /* Use the saved entry after a successful return */
    HOME_EVENT_RETURN_SUCCESS_EMPTY = 6, /* Use the successful return scene without a saved entry */
    HOME_EVENT_RETURN_FAILED = 7, /* Use the saved entry after a failed return */
    HOME_EVENT_RETURN_FAILED_EMPTY = 8, /* Use the failed return scene without a saved entry */
    HOME_EVENT_NIKO_MORNING = 9, /* Start Niko’s morning event after F_sero_end and clear the quarrel flag */
    HOME_EVENT_NIKO_STEP = 10, /* Play the one-time Niko event gated by F_s04_niko_step */
};

/* TownEventState.dispatchState tracks the progress of home event dispatch. */
enum HomeDispatchState {
    HOME_DISPATCH_READY = 0, /* Nothing has been sent yet */
    HOME_DISPATCH_PENDING = 1, /* Allow the pending dialogue to reserve its sequence and advance */
    HOME_DISPATCH_COMPLETE = 2, /* The event has been sent; the counter stays here */
};
extern TownEventState *town_event_state;


/* Two signed arguments selected from the town event data tables by select_event_data_table.
 * start_dispatch_event and reserve_event_sequence_and_advance pass them to service +0x2F8. */
typedef struct TownEventArgumentPair16 {
    short stream_index; /* first town_seq_reserve argument (service +0x2F8, script call 190); 0x27 in the active-event handler */
    short sequence_command; /* second town_seq_reserve argument; 0x200 at every literal call */
} TownEventArgumentPair16;

#endif
