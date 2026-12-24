#include "shared/object_node.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"

#include "dungeon/monster/beldo_large_data.h"

/* Creates object 0x112 and initializes its position and render state. */
void create_encounter_actor_object(void) {
    ObjectNodeHeader *object;
    EncounterBurstBody *body;
    void *body_storage;
    SpriteFrameState *render_state;
    ObjectPosition *position;
    void *position_storage;

    object = allocate_flagged_object_node(NODE_WITH_ANIMATION);
    if (object != 0) {
        render_state = object->sprite;
        body_storage = object + 1;
        body = body_storage;
        body->ticks = 0;
        object->update_callback = update_beldo_particle_burst;
        register_node(object, project_sprite_chain);
        position_storage = object->position;
        position = position_storage;
        render_state->flags |= SPRITE_HIDDEN;
        position->x.w.i = view_reference_entity.x.w.i;
        position->y.w.i = view_reference_entity.y.w.i;
        position->z.w.i = view_reference_entity.z.w.i;
        render_state->scale_x = render_state->scale_y = ONE;
        render_state->color.c.r = render_state->color.c.g = render_state->color.c.b = COLOR_NEUTRAL_LEVEL;
        encounter_recovery_flag = 0;
    }
}
