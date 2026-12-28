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
extern TownEventState *town_event_state;


/* Paired town-event arguments returned by select_event_data_table. */
/* Two signed arguments selected from the town event data tables by select_event_data_table.
 * start_dispatch_event and reserve_event_sequence_and_advance pass them to service +0x2F8. */
typedef struct TownEventArgumentPair16 {
    short stream_index; /* first town_seq_reserve argument (service +0x2F8, script call 190); 0x27 in the active-event handler */
    short sequence_command; /* second town_seq_reserve argument; 0x200 at every literal call */
} TownEventArgumentPair16;

#endif
