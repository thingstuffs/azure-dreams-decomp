#include "frontend/card/choice_panel.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"


/* Advance the two cursor animations of the devkit card slot menu by one tick. */
void card_dev_advance_slot_stream_pair(CardDevSlotMenu *panel) {
    advance_timed_tagged_stream_8004DCCC(&panel->cursors[0]);
    advance_timed_tagged_stream_8004DCCC(&panel->cursors[1]);
}
