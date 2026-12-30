#include "common.h"
#include "town/scene/resource_request_data.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"

#include "town/event/state.h"
#include "town/person/object/set_direction_animations.h"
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
    TownObjectRecord *body;
    ObjectPosition *position;
    SpriteFrameState *render_data;

    object = create_town_effect_object(NULL, NULL, update_kewne_follower, NULL);
    body = NODE_BODY(object);
    if (object != NULL) {
        position = object->position;
        render_data = object->sprite;
        body->shared_animation = 1;
        render_data->animation_resource = loaded_town_sprite_bundle_slots[0];
        set_direction_animations(body, render_data, person_object_spawn_entries);
        register_node_if_unregistered(body, project_sprite_chain);
        fill_position_history();
        body->work_90 = 0;
        body->state_callback = move_person_toward_sample;
        body->sequence_step = 0;
        position->x.w.i = view_reference_entity.x.w.i;
        position->y.w.i = view_reference_entity.y.w.i;
        position->z.w.i = view_reference_entity.z.w.i - get_map_cell_height_offset(position);
    }
}
