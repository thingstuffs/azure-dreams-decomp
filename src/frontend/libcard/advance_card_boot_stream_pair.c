#include "common.h"
#include "engine/graphics.h"
#include "frontend/libcard.h"
#include "frontend/libcard/paired_choice.h"


/* Advance the two choice cursor animations of the card chooser by one tick. */
void advance_card_boot_stream_pair(CardChoiceOwner *choice) {
    advance_timed_tagged_stream(&choice->choice_cursors[0]);
    advance_timed_tagged_stream(&choice->choice_cursors[1]);
}
