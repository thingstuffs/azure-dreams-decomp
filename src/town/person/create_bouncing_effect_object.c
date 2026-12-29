#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/vector.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "slus.h"
struct Dst;
struct Elem;
#include "town/person.h"
#include "shared/sprite_source.h"
#include "town/person/falling_effect_data.h"


/* Start a bouncing sprite 36 units above the supplied position with bounce index 2. */
void * create_bouncing_effect_object(ObjectPosition *source_pos) {
    ObjectPosition *position;
    TownObjectRecord *object_state;
    SpriteFrameState *render_state;
    ObjectNodeHeader *object;
    s32 offset_z;

    object = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    if (object == NULL) {
        return 0;
    }
    position = object->position;
    render_state = object->sprite;
    object_state = NODE_BODY(object);
    position->x.v = source_pos->x.v;
    position->y.v = source_pos->y.v;
    offset_z = source_pos->z.v + (-0x240000);
    position->velocity_x.v = WORLD_UNITS(16);
    position->velocity_y.v = 0;
    position->z.v = offset_z;
    object->update_callback = &call_owner_callback;
    object_state->work_90 = 2;
    set_bounce_velocity(object_state, position, render_state);
    render_state->scale_x = render_state->scale_y = ONE;
    render_state->color.word = COLOR_NEUTRAL;
    select_record_entry_and_value(render_state, &falling_object_sprite_sources, 0);
    register_node_if_unregistered(object_state, project_sprite_chain);
    return object;
}
