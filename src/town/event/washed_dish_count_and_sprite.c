#include "shared/town_object.h"
#include "shared/object_node.h"
/* The washed dish object: sets up its sprite and counter, retires it when ruled out and keeps dish_counter within 0
 * to 20. */
#include "town/event/washed_dish_count_and_sprite.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "engine/node.h"

/* Start the dish count and sprite index at 20, register the sprite and install select_washed_dish_record_or_retire. */
#include "town/menu/object_setup.h"
#include "shared/slus_callbacks.h"

void init_washed_dish_effect(TownObjectRecord *object, ObjectPosition *unused_position,
                             struct SpriteFrameState *sprite) {
    SpritePartCommand *resource_base;

    NODE_HEADER(object)->update_callback = &select_washed_dish_record_or_retire;
    dish_counter = 20;
    resource_base = washed_dish_sprite_sources;
    sprite->source = &resource_base[20];
    register_node_if_unregistered(object, (project_sprite_chain));
}

/* Retires the dish once its spawn flag or the window rules it out; otherwise keeps dish_counter within 0 to 20 and
 * sets the dish sprite. */
void select_washed_dish_record_or_retire(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    TownSpawnEntry *spawn_entry;

    if (classify_object_by_spawn_flags_and_window(object, position) != TOWN_BOUNDS_KEEP) {
        spawn_entry = object->spawn_entry;
        if (spawn_entry != NULL) {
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
    sprite->source = &washed_dish_sprite_sources[washed_dish_sprite_indices[1]];
}

/* washed_dish_suu_set: Set and return the washed dish count. */
s32 washed_dish_suu_set(s32 new_count) {
    dish_counter = new_count;
    return new_count;
}

/* washed_dish_suu_inc: Decrement the washed dish count, clamp it to zero, and return it. */
s32 washed_dish_suu_inc(void) {
    dish_counter--;
    if (dish_counter < 0) {
        dish_counter = 0;
    }
    return dish_counter;
}
