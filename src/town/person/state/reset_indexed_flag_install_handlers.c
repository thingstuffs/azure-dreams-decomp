#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"
#include "records/Rec_D_80082E80.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/object_setup.h"
#include "town/person/state.h"
#include "town/person/object.h"
#include "town/data.h"
#include "town/person/object_slot_context_g00665.h"

/* Reset the indexed flag, install handlers, and update the object on input flags 0x6000. */
void reset_indexed_flag_install_handlers(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *input) {
    if (input->flags & SPRITE_ANIM_DONE) {
        initialize_object_entries(object, input, person_menu_object_entries);
        object_index_slots[object->slot].motion_id = 0;
        object->state_handlers = town_actor_mode_13_state_handlers;
        object->indexed_handlers = town_actor_mode_13_indexed_handlers;
        object->animation_tables.as_pv = town_actor_mode_13_animation_tables;
        object->descriptor = &town_actor_mode_13_descriptor;
        object->bounds_index = 1;
        object->flip_inverted = (u8) (object->flip_inverted | 1);
        apply_object_setup_and_update(object, position, input);
    }
}
