#include "shared/runtime_dispatch.h"
#include "shared/game_state.h"
#include "shared/object_node.h"
#include "common.h"

#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "dungeon/menu/state.h"
#include "shared/game_work.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/player/item.h"
#include "dungeon/system.h"
#include "engine/entity.h"
#include "engine/texture.h"
#include "engine/resource.h"
#include "slus.h"
#include "sdk/memory.h"
#include "dungeon/item/effect.h"
#include "dungeon/player.h"
#include "dungeon/data.h"
#include "dungeon/actor/actor_page.h"
#include "dungeon/menu.h"
#include "shared/actor_status_flags.h"
extern M2C_UNK D_80021268;

/* Advances the dungeon transition through its delay, setup, and completion phases. */
void update_floor_exit_transition(PlayerRecord *state, ObjectPosition *unused,
                                  SpriteFrameState *tile, ActorRecord *actor)
{
    DungeonActorPage *transition_base;
    RuntimeDispatchState *dispatch;
    s32 slot_index;
    ActorRecord *slot_object;
    void *load_status;
    u16 wait_ticks;
    u8 phase;
    DungeonMenuAction *menu_action;
    ObjectNodeHeader *created_object;
    s16 *type_values;
    s32 command;
    s32 zero_arg_1;
    s32 zero_arg_2;
    u32 zero_arg_3;
    u16 flags_2;

    phase = state->actor.action_phase;
    switch (phase) {
    case 0:
        slot_index = 1;
        state->actor.action_timer = 0U;
        create_map_position_object((tile->tile_x << 6) | 0x20, (tile->tile_y << 6) | 0x20);
        type_values = &actor_event_values;
        actor->flags1C = (actor->flags1C | ACTOR_REFRESH_GROUND);
        do {
            slot_object = state->actor.tail.player.familiars[slot_index];
            if (slot_object != 0) {
                create_orbiting_teleport_effect(slot_object, type_values[get_entity_class(slot_object)], (s16)slot_index, 0);
            }
            slot_index -= 1;
        } while (slot_index >= 0);
        state->actor.action_phase = (u8) (state->actor.action_phase + 1);
    /* fallthrough */
    case 1:
        wait_ticks = state->actor.action_timer + 1;
        state->actor.action_timer = wait_ticks;
        if ((s16) wait_ticks < 0x3D) {
            break;
        }
        transition_base = (DungeonActorPage *)0x800E0000;
        if (GAME_STATE->log.head.flags & 4) {
            if (transition_base->button_latch != 0) {
                break;
            }
            transition_base->button_latch = 1;
            request_scene_dispatch_state(3U);
            break;
        }
        snapshot_inventory_and_familiars(state);
        snapshot_inventory_familiar_records();

        memcpy(&GAME_STATE->saved_log_header, &GAME_STATE->log.head, sizeof(GAME_STATE->saved_log_header));
        GAME_STATE->log.head.flags = 0;
        GAME_STATE->log.head.length = 0;
        GAME_STATE->log.head.repeat = 0;
        GAME_STATE->log.head.cursor = 0;
        check_action_boundary_and_set_flag();
        if (GAME_STATE->dungeon_mode_state != 0) {
            if (GAME_STATE->dungeon_mode_state == 1) {
                GAME_STATE->dungeon_floor = GAME_STATE->dungeon_floor + 1;
                reset_tagged_entry_states();
                GAME_STATE->dungeon_mode_state = 0;
            } else {
                GAME_STATE->dungeon_floor = GAME_STATE->dungeon_floor + 1;
            }
        } else {
            GAME_STATE->dungeon_floor = GAME_STATE->dungeon_floor + 1;
        }
        play_sound_if_enabled(0x514);
        menu_action = &dungeon_menu_action_state;
        menu_action->open = (void *)&D_80021268;
        selected_item_record_alias.request = 0;
        dungeon_floor_flags |= 0x2000;
        state->actor.action_phase = (u8) (state->actor.action_phase + 1);
        break;
    case 2:
        load_status = create_expanding_screen_rectangle();
        floor_exit_screen_rectangle = load_status;
        if (load_status == 0) {
            break;
        }
        state->actor.action_phase = (u8) (state->actor.action_phase + 1);
        break;
    case 3:
        menu_action = &dungeon_menu_action_state;
        created_object = menu_action->open(menu_action->owner, menu_action->argument);
        state->wait_object = created_object;
        if (created_object == NULL) {
            return;
        }
        state->actor.action_phase = (u8) (state->actor.action_phase + 1);
    /* fallthrough */
    case 4:
        created_object = state->wait_object;
        if (!(created_object->flags & NODE_REMOVE)) {
            break;
        }
        request_scene_dispatch_state(scene_mode_code);
        current_dungeon_floor = (u16)GAME_STATE->dungeon_floor;
        mark_sprite_resources_for_purge();
        state->actor.action_phase = (u8) (state->actor.action_phase + 1);
        break;
    case 16:
        transition_base = (DungeonActorPage *)0x800E0000;
        if (GAME_STATE->log.head.flags & 4) {
            if (transition_base->button_latch != 0) {
                break;
            }
            transition_base->button_latch = 1;
            request_scene_dispatch_state(3U);
            break;
        }
        snapshot_inventory_and_familiars(state);
        snapshot_inventory_familiar_records();

        command = 6;
        zero_arg_1 = 0;
        zero_arg_2 = zero_arg_1;
        zero_arg_3 = zero_arg_1;
        dispatch = &runtime_dispatch_state;
        flags_2 = 0x8000;
        dispatch->flags16 = flags_2;
        request_scene_state_with_parameters(command, zero_arg_1, zero_arg_2, zero_arg_3, 0x8000);
        state->actor.action_phase = (u8) (state->actor.action_phase + 1);
    /* fallthrough */
    case 17:
    default:
        break;
    }
    g_game_work.view.slot[0].callback = 0;
    g_game_work.view.slot[2].callback = 0;
    dungeon_floor_flags |= 0x40000;
    return;
}
