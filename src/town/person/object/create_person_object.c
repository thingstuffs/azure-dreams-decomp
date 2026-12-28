#include "common.h"
#include "town/scene/resource_request_data.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"

#include "town/event/state.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "town/person.h"
#include "engine/node.h"
#include "town/person/object.h"
#include "town/person/state_updates.h"
#include "town/data.h"
#include "town/person/motion.h"


/* Creates the follower for a player carrying Kewne: it starts at the player's position, raised by the map step, and
 * moves by history samples. */
void create_kewne_follower(void) {
    ObjectNodeHeader *object;
    TownObjectRecord *state;
    ObjectPosition *position;
    SpriteFrameState *render_data;

    object = create_town_effect_object(0, 0, update_kewne_follower, 0);
    state = NODE_BODY(object);
    if (object != NULL) {
        position = object->position;
        render_data = object->sprite;
        state->shared_animation = 1;
        render_data->animation_resource = loaded_town_sprite_bundle_slots[0];
        set_direction_animations(state, render_data, person_object_spawn_entries);
        register_node_if_unregistered(state, project_sprite_chain);
        fill_position_history();
        state->unk_90 = 0;
        state->state_callback = move_person_toward_sample;
        state->sequence_step = 0;
        position->x.w.i = view_reference_entity.x.w.i;
        position->y.w.i = view_reference_entity.y.w.i;
        position->z.w.i = view_reference_entity.z.w.i - get_map_cell_height_offset(position);
    }
}
