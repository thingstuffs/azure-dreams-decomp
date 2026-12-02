#include "slus/map_state.h"
#include "town/player/record.h"
#include "shared/game_state.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
/* selection object action. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_80096098. */
#include "town/player/selection_object_action_g00534.h"
#include "town/scene/collision.h"
#include "town/player.h"
#include "town/menu.h"

/* Returns whether the town state matches one of the accepted state pairs. */
s32 is_town_state_pair_accepted(void) {
    s32 isAcceptedStatePair;
    s16 primaryState;
    s16 secondaryState;

    isAcceptedStatePair = 0;
    primaryState = map_runtime_state.scene_selector;
    if (primaryState == 12) {
        secondaryState = map_runtime_state.map_index;
        if (secondaryState == 6 ||
            secondaryState == 8 ||
            secondaryState == 9 ||
            secondaryState == 42 ||
            secondaryState == primaryState ||
            secondaryState == 43) {
            isAcceptedStatePair = 1;
        }
    }
    return isAcceptedStatePair;
}

/* Initialize the global context record using its two stored values. */
void initialize_town_context_action(void) {
    ObjectNodeHeader *context = &scene_object_list_anchor;
    initialize_scene_action_record(NODE_BODY(context),
                  context->position,
                  context->sprite);
}

/* Checks the current selection, displays rejection messages, or creates and selects an object. */
void create_selected_town_object(void) {
    Unk96134Work work;
    ObjectNodeHeader *data;
    TownPlayerRecord *object;
    ObjectPosition *position;
    SpriteFrameState *callback_data;
    ObjectNodeHeader *created_entry;
    u32 state_code;
    s32 state_index;
    s32 state_is_12_or_13;
    s32 is_available;
    s32 mode;

    data = &scene_object_list_anchor;
    object = NODE_BODY(data);
    position = data->position;
    callback_data = data->sprite;

    if (item_menu_scene_state.unk8 == 3) {
        DungeonItemEntry *source = (DungeonItemEntry *)(unsigned long)(u32)item_menu_scene_state.unk0;

        work.bytes.unk0 = source->unk_00;
        state_code = source->kind;
        work.bytes.unk1 = state_code;
        work.bytes.unk2 = source->amount;
        work.bytes.unk3 = source->unk_03;
        state_index = state_code - 0x12;
        state_is_12_or_13 = (u32)state_index < 2;
        is_available = is_map_state_in_special_range() == 1;

        switch (is_available) {
        case 0: {
            if (is_town_state_pair_accepted() != 0) {
                write_resource_command(item_suffix_strings_ball_fruit_seed, 0x11);
            } else if (count_live_item_links() >= 0x12) {
                write_resource_command(item_suffix_strings_herb, 0x11);
            } else if (work.bytes.unk1 == 0x13) {
                write_resource_command(town_drop_monster_rejected_message, 0x11);
            } else {
                break;
            }
            set_deferred_dispatch_handler(object, position, callback_data);
            town_player_action_callback = (void (*)(void *, void *, void *))&town_motion_action_address;
            town_interaction_pending = 0;
            return;
        }
        default: {
            if (work.bytes.unk1 != 0x13) {
                if (work.bytes.unk1 == 0x12) {
                    mode = find_target_index_in_list();
                    if (find_free_entry_index(GAME_STATE->town_monster_entries, town_record_capacities[mode]) == -1) {
                        write_resource_command(town_monster_entries_full_message, 0x11);
                        set_deferred_dispatch_handler(object, position, callback_data);
                        town_player_action_callback = (void (*)(void *, void *, void *))&town_motion_action_address;
                        town_interaction_pending = 0;
                        return;
                    }
                } else {
                    write_resource_command(town_special_range_item_rejected_message, 0x11);
                    set_deferred_dispatch_handler(object, position, callback_data);
                    town_player_action_callback = (void (*)(void *, void *, void *))&town_motion_action_address;
                    town_interaction_pending = 0;
                    return;
                }
            }
            break;
        }
        }

        work.pos[0].v = position->x.v;
        work.pos[1].v = position->y.v;
        work.pos[2].v = position->z.v + town_target_height_offset;
        mode = 0;
        if (state_is_12_or_13) {
            mode = is_available != 0;
        }
        created_entry = create_selection_entry_object((DungeonItemEntry *)(unsigned long)(u32)item_menu_scene_state.unk0, work.pos, mode);
        if (created_entry != 0) {
            MovingCollider *state = &town_actor_control.collider;
            void *next_object;

            next_object = NODE_BODY(created_entry);
            object->carried_object = next_object;
            state->head.selected = next_object;
            state->selected_face = 0;
            initialize_actor_movement_interaction_action(object, position, callback_data);
            return;
        }
        initialize_scene_action_record(object, position, callback_data);
        return;
    }

    town_player_action_callback(object, position, callback_data);
}
