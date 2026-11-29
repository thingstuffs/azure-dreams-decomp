#include "common.h"
#include "town/person.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"

extern s32 timed_reaction_entries[];
extern u8 D_800C9F58[];
extern s8 D_800826B8;


/* Initializes entries from timed_reaction_entries, clears D_800826B8, and installs D_800C9F58 with count four. */
void initialize_actor_slot_eleven_countdown(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *output) {
    initialize_object_entries(actor, output, timed_reaction_entries);
    D_800826B8 = 0;
    actor->handler = D_800C9F58;
    actor->timer = 4;
}
