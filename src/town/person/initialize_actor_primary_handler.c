#include "common.h"
#include "town/person.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "town/person/state_updates.h"
#include "town/person/action_heading_tables.h"

/* Starts Nico walking off the screen; once Nico is out of view, F_act_niko is set and Nico leaves the scene. */
void start_nico_leaving_screen(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    set_direction_animations(actor, sprite, primary_reaction_entries);
    actor->handler = advance_nico_reaction;
}
