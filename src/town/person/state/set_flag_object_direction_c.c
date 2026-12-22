#include "common.h"
#include "town/person/state.h"


/* Sets unk_72 to 0xC00 and increments the unk_68 counter. */
void set_flag_object_heading_three_quarter_turn(TownObjectRecord *object) {
    object->heading = 0xC00;
    object->phase++;
}
