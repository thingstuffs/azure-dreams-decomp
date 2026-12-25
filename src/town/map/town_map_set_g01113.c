#include "engine/graphics/sprite_animation.h"
#include "engine/object.h"
#include "shared/object_node.h"
#include "slus.h"

struct ObjectNodeHeader;
/* Town map set. */
#include "town/map/town_map_set_g01113.h"
#include "town/map.h"
#include "engine/window.h"
#include "dungeon/level/townmap.h"

/* Allocates and links eleven town map objects; returns 0 if allocation fails and 1 after setup. */
s32 town_map_set(u8 *entries, s32 entry_count)
{
    ObjectNodeHeader *objects[12];
    WindowModel *resources[12];
    s32 index = 0;
    ObjectNodeHeader **object_slot = objects;
    WindowModel **resource_slot = resources;
    ObjectNodeHeader **array_start;
    ObjectNodeHeader *new_object;
    WindowModel *new_resource;
    s32 link_index;
    TownMapBody *linked_data;
    TownMapBody *object_data;

    do {
        new_object = allocate_flagged_object_node(NODE_WITH_PLAIN_SPRITE);
        if (new_object == 0) {
            break;
        }
        new_resource = find_free_pool_record();
        if (new_resource == 0) {
            break;
        }
        init_unit_scale_record(new_resource, 0);
        *object_slot++ = new_object;
        *resource_slot++ = new_resource;
        index++;
    } while (index < 11);

    if (index < 11) {
        if (object_slot != objects) {
            array_start = objects;
            do {
                object_slot--;
                unlink_active_node(*object_slot);
                push_node_onto_free_list(*object_slot);
            } while (object_slot != array_start);
        }
        if (resource_slot != resources) {
            WindowModel **resource_start = resources;
            do {
                resource_slot--;
                clear_word(&(*resource_slot)->in_use);
            } while (resource_slot != resource_start);
        }
        return 0;
    }

    object_slot = objects;
    resource_slot = resources;
    for (index = 0; index < 11; index++) {
        link_index = town_map_link_slots[index];
        if (link_index == index) {
            linked_data = 0;
        } else {
            linked_data = NODE_BODY(objects[link_index]);
        }
        object_data = NODE_BODY(*object_slot);
        object_data->selection = 0;
        object_data->entry_count = entry_count;
        object_data->entries = entries;
        initialize_town_map_object_state(index, linked_data, *object_slot++, *resource_slot++);
    }
    town_map_status = 0;
    return 1;
}

/* town_map_del: flag the town map for deletion and return success. */
s32 town_map_del(void) {
    town_map_status = 0xFF;
    return 1;
}

/* Clears the town map status byte and returns one. */
s32 clear_town_map_status(void) {
    town_map_status = 0;
    return 1;
}

/* Initializes a town object and its state for the selected type. */
void initialize_town_map_object_state(s32 mode, TownMapBody *parent, ObjectNodeHeader *init_context, WindowModel *target_object) {
    TownMapBody *record;
    ObjectPosition *transform;
    SpriteFrameState *display;
    WindowModel *parent_model;
    const WindowParameters **mode_table;
    const WindowParameters *mode_entry;


    init_context->update_callback = run_map_object_callback;
    register_node(init_context, draw_linked_sprite_nodes);
    transform = init_context->position;
    display = init_context->sprite;

    record = NODE_BODY(init_context);
    parent_model = 0;
    if (parent != 0) {
        parent_model = parent->context;
    }
    init_unit_scale_record(target_object, parent_model);
    mode_table = town_map_window_parameters;
    record->context = target_object;
    target_object->ordering_depth = 2;
    record->unk_04 = 0;
    record->type_id = mode;
    mode_entry = mode_table[mode];
    if (mode_entry != 0) {
        record->window_callback = draw_window_rects;
        copy_window_params(NODE_BODY(init_context), mode_entry);
    } else {
        record->window_callback = 0;
    }
    record->unk_60 = 0;
    display->color.word = COLOR_NEUTRAL;
    if (mode >= 9 && mode <= 10) {
        select_record_entry_and_value(display, &town_map_marker_sprite_source, 0);
    } else {
        display->source = 0;
    }
    if (mode == 0) {
        transform->x.w.i = 0x20;
        transform->y.w.i = -0x20;
        transform->z.w.i = 0x200;
    }
    if (mode == 10) {
        record->selection = 0;
        town_map_selection = *record->entries;
    }
    record->update = advance_town_map_countdown_callback;
    record->timer = (s8)town_map_countdown_ticks[mode];
    record->next_update = town_map_next_updates[mode];
    if (mode == 9) {
        unlink_node_if_registered(record);
    }
}
