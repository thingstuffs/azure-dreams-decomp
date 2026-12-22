#include "shared/town_object.h"
#include "shared/object_node.h"
/* Initializes timed resource objects, finalizes them, and updates the washed dish counter. */
#include "town/menu/washed_dish_effects_g00584.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "engine/node.h"

/* Initialize the object state, shared counter, context resource, and callback. */
#include "town/menu/object_setup.h"
#include "shared/slus_callbacks.h"

void initialize_washed_dish_effect(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context) {
    TownRecord *resource_base;

    NODE_HEADER(object)->update_callback = &select_washed_dish_record_or_retire;
    dish_counter = 0x14;
    resource_base = washed_dish_sprite_sources;
    context->source = &resource_base[20];
    register_node_if_unregistered(object, (project_sprite_chain));
}

/* Clears and flags a handled object, or clamps the town index and selects a record. */
void select_washed_dish_record_or_retire(TownObjectRecord *object, ObjectPosition *check_context, SpriteFrameState *record_holder)
{
    TownSpawnEntry *spawn_entry;

    if (classify_object_against_bounds(object, check_context) != 0) {
        spawn_entry = object->spawn_entry;
        if (spawn_entry != 0) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }

    if (dish_counter < 0) {
        dish_counter = 0;
    } else if (dish_counter >= 21) {
        dish_counter = 20;
    }
    record_holder->source = &washed_dish_sprite_sources[washed_dish_sprite_indices[1]];
}

/* washed_dish_suu_set: Set and return the washed dish count. */
s32 washed_dish_suu_set(s32 new_count) {
    s32 dish_count = new_count;

    dish_counter = dish_count;
    return dish_count;
}

/* washed_dish_suu_inc: Decrement the washed dish count, clamp it to zero, and return it. */
s32 washed_dish_suu_inc(void) {
    dish_counter--;
    if (dish_counter < 0) {
        dish_counter = 0;
    }
    return dish_counter;
}
