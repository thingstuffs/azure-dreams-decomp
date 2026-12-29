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
#include "dungeon/player/button_latch_data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/menu_cache_actor_choice.h"
#include "shared/action_log_codes.h"
#include "shared/audio_commands.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/level/floor_flags.h"

/* Runs the floor exit: saves the carried state and either loads the next floor or returns to town; on the demo floor
 * goes to the title screen. */
void update_floor_exit_transition(PlayerRecord *player, ObjectPosition *unused_position,
                                  SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 slot_index;
    ActorRecord *slot_object;
    void *rectangle_node;
    DungeonMenuAction *menu_action;
    ObjectNodeHeader *created_object;
    s16 *type_values;
    s32 command;
    s32 zero_arg_1;
    s32 zero_arg_2;
    u32 zero_arg_3;

    switch (player->actor.action_phase) {
    case FLOOR_EXIT_BEGIN:
        slot_index = 1;
        player->actor.action_timer = 0;
        create_floor_exit_platform(tile_origin(sprite->tile_x) | TILE_SIZE / 2, tile_origin(sprite->tile_y) | TILE_SIZE / 2);
        type_values = &teleport_hue_by_class;
        actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
        do {
            slot_object = player->actor.tail.player.familiars[slot_index];
            if (slot_object != 0) {
                create_orbiting_teleport_effect(slot_object, type_values[get_entity_class(slot_object)], slot_index, 0);
            }
            slot_index -= 1;
        } while (slot_index >= 0);
        player->actor.action_phase++;
    /* fallthrough */
    case FLOOR_EXIT_NEXT_FLOOR:
        player->actor.action_timer++;
        if (player->actor.action_timer < 0x3D) {
            break;
        }
        if (GAME_STATE->log.head.flags & LOG_DEMO_FLOOR) {
            if (dungeon_button_latch != 0) {
                break;
            }
            dungeon_button_latch = 1;
            request_scene_dispatch_state(SCENE_TITLE);
            break;
        }
        snapshot_inventory_and_familiars(player);
        snapshot_inventory_familiar_records();

        memcpy(&GAME_STATE->saved_log_header, &GAME_STATE->log.head, sizeof(GAME_STATE->saved_log_header));
        GAME_STATE->log.head.flags = 0;
        GAME_STATE->log.head.write_index = 0;
        GAME_STATE->log.head.repeat = 0;
        GAME_STATE->log.head.cursor = 0;
        set_music_hold_for_floor_change();
        if (GAME_STATE->dungeon_mode_state != DUNGEON_MODE_STORY) {
            if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_FIRST_VISIT) {
                GAME_STATE->dungeon_floor++;
                convert_first_visit_kewne_to_kewne();
                GAME_STATE->dungeon_mode_state = DUNGEON_MODE_STORY;
            } else {
                GAME_STATE->dungeon_floor++;
            }
        } else {
            GAME_STATE->dungeon_floor++;
        }
        play_sound_if_enabled(AUDIO_ACCEPT);
        menu_action = &dungeon_menu_action_state;
        menu_action->open = create_floor_exit_message;
        selected_item_record_alias.request = 0;
        dungeon_floor_flags |= FLOOR_MAP_VIEW_HIDDEN;
        player->actor.action_phase++;
        break;
    case FLOOR_EXIT_CLOSE_VIEW:
        rectangle_node = create_expanding_screen_rectangle();
        floor_exit_screen_rectangle = rectangle_node;
        if (rectangle_node == 0) {
            break;
        }
        player->actor.action_phase++;
        break;
    case FLOOR_EXIT_OPEN_MENU:
        menu_action = &dungeon_menu_action_state;
        created_object = menu_action->open(menu_action->owner, menu_action->argument);
        player->wait_object = created_object;
        if (created_object == NULL) {
            return;
        }
        player->actor.action_phase++;
    /* fallthrough */
    case FLOOR_EXIT_WAIT_MENU:
        created_object = player->wait_object;
        if (!(created_object->flags & NODE_REMOVE)) {
            break;
        }
        request_scene_dispatch_state(current_scene);
        current_dungeon_floor = GAME_STATE->dungeon_floor;
        mark_sprite_resources_for_purge();
        player->actor.action_phase++;
        break;
    case FLOOR_EXIT_LEAVE_TOWER:
        if (GAME_STATE->log.head.flags & LOG_DEMO_FLOOR) {
            if (dungeon_button_latch != 0) {
                break;
            }
            dungeon_button_latch = 1;
            request_scene_dispatch_state(SCENE_TITLE);
            break;
        }
        snapshot_inventory_and_familiars(player);
        snapshot_inventory_familiar_records();

        command = SCENE_TOWN_ENTRY;
        zero_arg_1 = 0;
        zero_arg_2 = zero_arg_1;
        zero_arg_3 = zero_arg_1;
        (&runtime_dispatch_state)->entry_flags = TOWN_ENTRY_FROM_DUNGEON;
        request_scene_state_with_parameters(command, zero_arg_1, zero_arg_2, zero_arg_3, TOWN_ENTRY_FROM_DUNGEON);
        player->actor.action_phase++;
    /* fallthrough */
    case FLOOR_EXIT_DONE:
    default:
        break;
    }
    g_game_work.view.slot[0].callback = 0;
    g_game_work.view.slot[2].callback = 0;
    dungeon_floor_flags |= FLOOR_CAMERA_LOCKED;
}
