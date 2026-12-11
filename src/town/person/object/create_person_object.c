#include "common.h"
#include "town/scene/resource_request_data.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#ifndef NULL
#define NULL 0
#endif

struct IntVector3;
extern void *create_town_effect_object(struct ObjectNodeHeader *parent, struct IntVector3 *position, void *update_callback, void *state_callback);
#include "town/person/object/initialize_object_entries_api.h"
#include "town/person.h"
#include "engine/node.h"
#include "town/person/object.h"
#include "town/person/state_updates.h"


/* Creates an object and initializes its state, rendering data, and position. */
void create_person_object(void) {
    ObjectNodeHeader *object;
    TownObjectRecord *state;
    ObjectPosition *position;
    SpriteFrameState *render_data;

    object = create_town_effect_object(0, 0, update_person_view_and_record, 0);
    state = NODE_BODY(object);
    if (object != NULL) {
        position = object->position;
        render_data = object->sprite;
        state->shared_animation = 1;
        render_data->animation_resource = loaded_town_resource_attributes[0];
        initialize_object_entries(state, render_data, D_800D1200);
        register_node_if_unregistered(state, project_sprite_chain);
        fill_position_history();
        state->unk_90 = 0;
        state->state_callback.as_pm = person_approach_state_address;
        state->sequence_step = 0;
        position->x.w.i = (u16) ((u16)view_reference_entity.x.w.i);
        position->y.w.i = (u16) ((u16)view_reference_entity.y.w.i);
        position->z.w.i = (s16) (((u16)view_reference_entity.z.w.i) - get_map_cell_step_size(position));
    }
}
