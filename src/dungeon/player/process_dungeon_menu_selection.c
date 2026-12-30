#include "dungeon/player/actor_sprite_sources.h"
#include "dungeon/item/message.h"
#include "dungeon/effect/screen/menu.h"
#include "slus.h"
#include "shared/item_ids.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "engine/entity/effect_slots.h"
#include "engine/menu.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/game_work.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/menu/state.h"
#include "dungeon/level.h"
#include "dungeon/player.h"
#include "dungeon/menu_cache_linked_actor.h"
#include "dungeon/player/input.h"
#include "dungeon/player/item.h"
#include "dungeon/player/object.h"
#include "dungeon/player/position.h"
#include "engine/graphics.h"

#include "dungeon/actor/state.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/familiar_frames.h"
#include "dungeon/actor/spell_effect_cache_data.h"
#include "dungeon/player/familiar_record.h"
#include "shared/actor_action_flags.h"
#include "shared/action_log_codes.h"
#include "dungeon/level/floor_flags.h"
enum DungeonItemMenuPhase {
    ITEM_MENU_INIT = 0,
    ITEM_MENU_OPEN = 1,
    ITEM_MENU_WAIT = 2,
};

/* SpeciesGrowthEntry.flags controls whether a special action skips the familiar facing prompt. */
enum SpeciesCommandFlags {
    /* Skip facing selection for the first special action and clear the pending menu choice */
    SPECIES_SPECIAL_SKIP_FACING = 1,
    /* Skip facing selection for the second special action and clear the pending menu choice */
    SPECIES_SPECIAL_ALT_SKIP_FACING = 2,
};

/* Open the dungeon menu, wait for it to close, then carry out the chosen item, familiar or floor exit request. */
void process_dungeon_menu_selection(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    s16 tile_x;
    s16 tile_y;
    u8 *anim_table;
    s32 item_slot;
    s16 familiar_slot;
    s32 floor_flags;
    s32 item_result;
    s32 direction;
    void *text_buffer;
    void *text_end;
    s32 skip_command_selection;
    u8 species_flags;
    s32 action_code;
    DungeonMenuAction *menu_action;
    ObjectNodeHeader *menu;
    ActorRecord *companion;
    ActorRecord *selected_companion;

    switch (player->actor.action_phase) {
    case ITEM_MENU_INIT:
        spell_effect_selector_cache = SPELL_CACHE_INVALID;
        decompress_image_from_vram_blocks();
        menu_action = &dungeon_menu_action_state;
        if (menu_action->open != create_animated_selection_menu_owner) {
            if (get_entity_effect_value(&actor->creature, STATUS_FROG) != 0) {
                sprite->frameTable = player_frog_direction_frames;
                select_record_entry_and_value(sprite,
                                              player_frog_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
            } else {
                if (actor->creature.state_flags & ACTOR_CARRYING) {
                    anim_table = player_carry_frames;
                } else {
                    anim_table = player_wait_frames;
                }
                sprite->frameTable = anim_table;
                set_sprite_animation_frame(sprite, anim_table[VIEW_DIRECTION(actor->creature.facing)],
                                           0, PLAYER_SPRITE_SLOT);
            }
        }
        player->actor.action_phase++;
    /* fallthrough */
    case ITEM_MENU_OPEN:
        menu_action = &dungeon_menu_action_state;
        menu = menu_action->open(menu_action->owner, menu_action->argument);
        player->wait_object = menu;
        if (menu == NULL) {
            return;
        }
        player->actor.action_timer = 0;
        selected_item_record_alias.subject.item = NULL;
        selected_item_record_alias.secondary_item = NULL;
        selected_item_record_alias.request = MENU_REQUEST_NONE;
        player->actor.action_phase++;
    /* fallthrough */
    case ITEM_MENU_WAIT:
        break;
    default:
        return;
    }
    menu = player->wait_object;
    if (menu->flags & NODE_REMOVE) {
        update_selection_tile_markers(NULL, 0);
        floor_flags = dungeon_floor_flags;
        player->wait_object = NULL;
        dungeon_floor_flags = floor_flags & ~FLOOR_MAP_VIEW_HIDDEN;
    }
    if (player->wait_object != NULL) {
        return;
    }
    switch (selected_item_action_alias) {
    case MENU_REQUEST_EQUIP:
        append_packed_action_record(actor, LOG_ACTION_USE_ITEM,
                                    get_item_slot_number(selected_item_record_alias.subject.item), 0);
        if (selected_item_record_alias.subject.item->kind == ITEM_KIND_SHIELD) {
            equip_or_remove_shield(actor, selected_item_record_alias.subject.item);
            selected_item_action_alias = MENU_REQUEST_NONE;
            break;
        }
        equip_or_remove_weapon(actor, selected_item_record_alias.subject.item);
        selected_item_action_alias = MENU_REQUEST_NONE;
        break;
    case MENU_REQUEST_TAKE_OFF:
        if (selected_item_record_alias.subject.item->kind == ITEM_KIND_SHIELD) {
            append_packed_action_record(actor, LOG_ACTION_USE_ITEM, get_item_slot_number(actor->creature.shield), 0);
            equip_or_remove_shield(actor, NULL);
            selected_item_action_alias = MENU_REQUEST_NONE;
            break;
        }
        append_packed_action_record(actor, LOG_ACTION_USE_ITEM, get_item_slot_number(actor->creature.weapon), 0);
        equip_or_remove_weapon(actor, NULL);
        selected_item_action_alias = MENU_REQUEST_NONE;
        break;
    case MENU_REQUEST_GIVE: {
        ActorRecord *action_owner = &player->actor;

        if (selected_item_record_alias.subject.item->flags & ITEM_IN_USE) {
            display_formatted_context_message(dungeon_menu_give_equipped_item_refused_message);
            selected_item_action_alias = MENU_REQUEST_NONE;
            break;
        }
        if (is_selectable_menu_target(action_owner->tail.player.familiars[COLLAR_SLOT_RED]) != 0 ||
            is_selectable_menu_target(action_owner->tail.player.familiars[COLLAR_SLOT_BLUE]) != 0) {
            begin_player_item_target_state(&player->actor, position, sprite, actor);
            return;
        }
        display_formatted_context_message(dungeon_menu_give_no_familiar_message);
        selected_item_action_alias = MENU_REQUEST_NONE;
        break;
    }
    case MENU_REQUEST_USE:
    case MENU_REQUEST_USE_4:
    case MENU_REQUEST_USE_ON_ITEM:
        item_result = dispatch_dungeon_category_action(actor, selected_item_record_alias.subject.item,
                                                       ITEM_ACTION_FROM_MENU, NULL);
        if (item_result >= 0) {
            item_slot = get_item_slot_number(selected_item_record_alias.subject.item);
            append_packed_action_record(actor, LOG_ACTION_USE_ITEM, item_slot,
                                        get_item_slot_number(selected_item_record_alias.secondary_item));
            if (item_result > 0) {
                goto block_64;
            }
        }
        if (item_result >= 0) {
            return;
        }
        if (selected_item_record_alias.subject.item->kind != ITEM_KIND_TRAP) {
            return;
        }
        player->actor.action_phase = 3;
        return;
    case MENU_REQUEST_HAVE:
        append_packed_action_record(actor, LOG_ACTION_HOLD_ITEM, 0,
                                    get_item_slot_number(selected_item_record_alias.subject.item));
        begin_holding_item(player, position, sprite, selected_item_record_alias.subject.item);
        selected_item_action_alias = MENU_REQUEST_NONE;
        break;
    case MENU_REQUEST_RETURN:
    case MENU_REQUEST_FREE:
        append_packed_action_record(actor, LOG_ACTION_FREE_OR_RETURN, 0,
                                    get_item_slot_number(selected_item_record_alias.subject.item));
        if (selected_item_record_alias.subject.item->flags & ITEM_IN_USE) {
            begin_familiar_removal_if_aware(player, position, sprite, selected_item_record_alias.subject.item);
            selected_item_action_alias = MENU_REQUEST_NONE;
            break;
        }
        direction = FACING_DIRECTION(actor->creature.facing);
        if (find_valid_nearby_position(NULL, sprite->tile_x + dir_step_x[direction],
                                       sprite->tile_y + dir_step_y[direction], &tile_x, &tile_y) == 0) {
            text_buffer = get_unused_text_buffer();
            text_end = append_entity_display_text(
                familiar_record_slots[selected_item_record_alias.subject.item->flags & FAMILIAR_RECORD_MASK],
                expand_text_control_codes(dungeon_menu_no_place_first_lead_message, text_buffer));
            clear_byte_and_advance(expand_text_control_codes(dungeon_menu_no_place_first_period_message, text_end));
            display_text_with_fullwidth_adjustment(text_buffer);
            selected_item_action_alias = MENU_REQUEST_NONE;
            break;
        }
        if (begin_familiar_summoning(player, position, sprite, selected_item_record_alias.subject.item) != 0) {
            return;
        }
        text_buffer = get_unused_text_buffer();
        text_end = append_entity_display_text(
            familiar_record_slots[selected_item_record_alias.subject.item->flags & FAMILIAR_RECORD_MASK],
            expand_text_control_codes(dungeon_menu_no_place_second_lead_message, text_buffer));
        clear_byte_and_advance(expand_text_control_codes(dungeon_menu_no_place_second_period_message, text_end));
        display_text_with_fullwidth_adjustment(text_buffer);
        goto block_64;
    case MENU_REQUEST_FUSE:
        begin_player_familiar_fusion(&player->actor, position, sprite, actor);
        player->wait_object = NULL;
        return;
    case MENU_REQUEST_EAT:
        begin_player_eating(&player->actor, position, sprite, actor);
        player->wait_object = NULL;
        goto block_64;
    case MENU_REQUEST_COMMAND:
        selected_companion = player->actor.tail.player.familiars[selected_item_record_alias.subject.familiar_slot];
        if (!(selected_companion->creature.state_flags & ACTOR_LIFTED)) {
            selected_companion->creature.target = NULL;
        }
        menu_action = &dungeon_menu_action_state;
        if (menu_action->open == create_linked_actor_submenu) {
            selected_item_action_alias = MENU_REQUEST_NONE;
            break;
        }
        companion = player->actor.tail.player.familiars[selected_item_record_alias.subject.familiar_slot];
        action_code = companion->creature.action_flags & ACTOR_ACTION_CODE_MASK;
        if (action_code >= TURN_ACTION_COMBINED_1 && action_code <= TURN_ACTION_COMBINED_3) {
            selected_item_action_alias = MENU_REQUEST_NONE;
            break;
        }
        if (action_code >= TURN_ACTION_SPECIAL && action_code <= TURN_ACTION_SPECIAL_2) {
            species_flags = species_growth_table[companion->creature.species].flags;
            if (action_code != TURN_ACTION_SPECIAL) {
                skip_command_selection = species_flags & SPECIES_SPECIAL_ALT_SKIP_FACING;
            } else {
                skip_command_selection = species_flags & SPECIES_SPECIAL_SKIP_FACING;
            }
            if (skip_command_selection != 0) {
                selected_item_action_alias = MENU_REQUEST_NONE;
                break;
            }
        }
        if (begin_familiar_command_selection(player, position, sprite,
                                             (s16)selected_item_record_alias.subject.familiar_slot,
                                             FAMILIAR_COMMAND_FROM_MENU) != 0) {
            return;
        }
        selected_item_action_alias = MENU_REQUEST_NONE;
        break;
    case MENU_REQUEST_HEAT_UP:
        player->action_item = selected_item_record_alias.subject.item;
        if (begin_player_egg_hatch(player, position, sprite, actor) != 0) {
            return;
        }
        selected_item_action_alias = MENU_REQUEST_NONE;
        break;
    case MENU_REQUEST_COLLAR_FIRST:
    case MENU_REQUEST_COLLAR_SECOND:
        familiar_slot = selected_item_record_alias.request - MENU_REQUEST_COLLAR_FIRST;
        actor->creature.action_param = familiar_slot;
        if (request_familiar_deployment_change(player, position, sprite, selected_item_record_alias.subject.item,
                                               familiar_slot) == 0) {
            return;
        }
        selected_item_action_alias = MENU_REQUEST_NONE;
        break;
    case MENU_REQUEST_PICK_UP:
    case MENU_REQUEST_PUT_IN:
        register_item_object_in_free_slot(selected_item_record_alias.subject.item, dungeon_menu_item_bag_full_lead_text,
                                          dungeon_menu_item_bag_full_tail_message, BAG_SHOW_SUCCESS_MESSAGE);
        goto block_64;
    case MENU_REQUEST_FLOOR_EXIT:
        begin_special_tile_transition(&player->actor, position, sprite, actor);
        return;
    case MENU_REQUEST_CLEAR_ONLY:
    default:
block_64:
        selected_item_action_alias = MENU_REQUEST_NONE;
    }
    if (player->wait_object != NULL) {
        return;
    }
    player->actor.action_work.player.input_flags |= PLAYER_CROSS_HELD;
    restore_player_control_callback(&player->actor, actor);
}
