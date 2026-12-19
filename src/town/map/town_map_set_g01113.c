#include "engine/graphics/sprite_animation.h"
#include "shared/object_node.h"
#include "slus.h"

struct ObjectNodeHeader;
/* Town map set.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_8008E0B8.
 */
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
        new_object = allocate_flagged_object_node(0x11);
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
                clear_word(&(*resource_slot)->unk_00);
            } while (resource_slot != resource_start);
        }
        return 0;
    }

    object_slot = objects;
    resource_slot = resources;
    index = 0;
    do {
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
        index++;
    } while (index < 11);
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
void initialize_town_map_object_state(s32 type_id, TownMapBody *parent, ObjectNodeHeader *object, WindowModel *context)
{
    s32 context_mode;
    const WindowParameters *type_data;
    WindowModel *parent_model;
    TownMapBody *state;
    SpriteFrameState *render_data;
    ObjectPosition *transform;
    const WindowParameters **type_table;
    TownMapUpdate *value_table_base;
    TownMapUpdate *value_table;
    const WindowParameters **type_entry;
    object->update_callback = run_map_object_callback;
    register_node(object, &town_map_tag);
    parent_model = 0;
    transform = object->position;
    render_data = object->sprite;
    state = NODE_BODY(object);
    if (parent != 0) {
        parent_model = parent->context;
    }
    init_unit_scale_record(context, parent_model);
    context_mode = 2;
    type_table = D_800CFB74;
    state->context = context;
    context->ordering_depth = context_mode;
    state->unk_04 = 0;
    state->type_id = type_id;
    type_entry = type_table - (-type_id);
    type_data = *type_entry;
    if (type_data != 0) {
        state->window_callback = &D_80037714;
        copy_window_params(NODE_BODY(object), type_data);
    }
    else {
        state->window_callback = 0;
    }
    state->unk_60 = 0;
    render_data->color.word = 0x808080;
    if (((u32) (type_id - 9)) < 2U) {
        select_record_entry_and_value(render_data, &town_map_marker_sprite_source, 0);
    }
    else {
        render_data->source = 0;
    }
    if (type_id == 0) {
        transform->x.w.i = 0x20;
        transform->y.w.i = -0x20;
        transform->z.w.i = 0x200;
    }
    if (type_id == 0xA) {
        state->selection = 0;
        town_map_selection = (s32) (*state->entries);
    }
    state->update = advance_town_map_countdown_callback;
    value_table_base = D_800CFC44;
    value_table = value_table_base;
    state->timer = (s16) ((s8) town_map_countdown_ticks[type_id]);
    state->next_update = value_table[type_id];
    if (type_id == 9) {
        unlink_node_if_registered(state);
    }
}
