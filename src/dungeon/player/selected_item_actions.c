#include "common.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/dir_step.h"
#include "shared/dungeon_actor_callbacks.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_item_entries.h"
#include "shared/dungeon_moving_views.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/item_ids.h"
#include "shared/monster_ids.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/slus_cd_callback.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "engine/cd_commands.h"
#include "engine/entity.h"
#include "engine/graphics.h"
#include "engine/resource.h"
#include "engine/texture.h"
#include "dungeon/actor.h"
#include "dungeon/actor/entity_resource_read_complete.h"
#include "dungeon/actor/object.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/data.h"
#include "dungeon/item.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/item/message.h"
#include "dungeon/level.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/menu/state.h"
#include "dungeon/monster/monster_resource_slots.h"
#include "dungeon/player.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/player/familiar_frames.h"
#include "dungeon/player/familiar_record.h"
#include "dungeon/player/input.h"
#include "dungeon/player/item.h"
#include "dungeon/player/state.h"
#include "dungeon/system.h"
#include "slus.h"

/* What the player does with the item that was selected: use it, or recall or summon the familiar that it holds.
 *
 * Inferred to be one original file from its switch tables: they lie on the disc in the order of their routines,
 * and between two of them stands the filling word that the compiler writes only inside a file. */

/* Dispatches an item effect or equipment update according to the item type. */
s16 dispatch_selected_item_use(PlayerRecord *player, s16 item_selector, s16 secondary_selector) {
    ObjectPosition *position;
    SpriteFrameState *saved_sprite;
    s16 item_result;
    u8 item_type;
    ActorRecord *actor = &player->actor;
    DungeonItemEntry *equipment_item;
    DungeonItemEntry *shield;

    position = NODE_HEADER(player)->position;
    saved_sprite = NODE_HEADER(player)->sprite;
    item_result = 1;
    selected_item_record_alias.subject.item = select_item_record_pointer(item_selector);
    if (secondary_selector != 0) {
        selected_item_record_alias.secondary_item = select_item_record_pointer(secondary_selector);
    } else {
        selected_item_record_alias.secondary_item = NULL;
    }
    item_type = selected_item_record_alias.subject.item->kind;
    switch (item_type) {
    case ITEM_KIND_SWORD:
    case ITEM_KIND_WAND:
        equipment_item = NULL;
        if (selected_item_record_alias.subject.item != actor->creature.weapon) {
            equipment_item = selected_item_record_alias.subject.item;
        }
        equip_or_remove_weapon(actor, equipment_item);
        break;
    case ITEM_KIND_SHIELD:
        shield = NULL;
        if (selected_item_record_alias.subject.item != actor->creature.shield) {
            shield = selected_item_record_alias.subject.item;
        }
        equip_or_remove_shield(actor, shield);
        break;
    case ITEM_KIND_HERB:
    case ITEM_KIND_FRUIT:
    case ITEM_KIND_SEED:
    case ITEM_KIND_BALL:
    case ITEM_KIND_SCROLL:
    case ITEM_KIND_CRYSTAL:
    case ITEM_KIND_BELL:
    case ITEM_KIND_GLASSES:
    case ITEM_KIND_LOUPE:
    case ITEM_KIND_SAND:
    case ITEM_KIND_GIFT:
    case ITEM_KIND_GOODS:
    case ITEM_KIND_TOWN_ITEM:
    case ITEM_KIND_COIN:
        item_result = dispatch_dungeon_category_action(actor, selected_item_record_alias.subject.item,
                                                       ITEM_ACTION_FROM_MENU, NULL);
        break;
    case ITEM_KIND_EGG:
        player->action_item = selected_item_record_alias.subject.item;
        begin_player_egg_hatch(player, position, saved_sprite, actor);
        break;
    case ITEM_KIND_FAMILIAR:
    case ITEM_KIND_ELEVATOR:
    case ITEM_KIND_TRAP:
    default:
        break;
    }
    return item_result;
}

/* Handles a recall of the chosen item's familiar: without ACTOR_PLAYER_AWARE it only shows a message, else removes it
 * (a stand-in fades out). */
void begin_familiar_removal_if_aware(void *player_data, ObjectPosition *unused_position,
                                     SpriteFrameState *unused_sprite, struct DungeonItemEntry *selection) {
    ActorRecord *removed_actor;
    PlayerRecord *player = player_data;

    ActorRecord *familiar;
    s32 index;
    s16 familiar_slot;

    familiar = familiar_record_slots[selection->flags & FAMILIAR_RECORD_MASK];
    if (!(familiar->creature.state_flags & ACTOR_PLAYER_AWARE)) {
        u8 *message;
        u8 *text;

        familiar_slot = find_player_familiar_slot(familiar);
        message = get_unused_text_buffer();
        if (familiar_slot >= 0) {
            text = expand_text_control_codes(dungeon_familiar_lost_resolve_lead_message, message);
            text =
                expand_text_control_codes(familiar_slot != COLLAR_SLOT_RED ? dungeon_familiar_blue_collar_label_message
                                                                           : dungeon_familiar_red_collar_label_message,
                                          text);
            text = expand_text_control_codes(dungeon_familiar_lost_resolve_tail_message, text - 3);
        } else {
            text = expand_text_control_codes(dungeon_familiar_collar_lost_resolve_message, message);
        }
        clear_byte_and_advance(text);
        display_text_with_fullwidth_adjustment(message);
        return;
    }

    index = find_replaced_familiar_slot(familiar);
    if (index >= 0) {
        familiar = player->actor.tail.player.familiars[index];
        if (familiar->creature.property_flags & ACTOR_STAND_IN) {
            familiar->creature.state_flags |= ACTOR_UNAVAILABLE;
            begin_actor_fade_out(familiar, NODE_HEADER(familiar)->position,
                                 NODE_HEADER(familiar)->sprite, familiar);
            return;
        }
    }

    index = find_player_familiar_slot(familiar);

    if (index >= 0) {
        removed_actor = player->actor.tail.player.familiars[index];
        removed_actor->action_id = ACTOR_STATE_REMOVAL;
    } else {
        removed_actor = player->actor.creature.target;
        removed_actor->action_id = ACTOR_STATE_REMOVAL;
    }
    removed_actor->action_phase = 0;
    removed_actor->action_callback.handler = NULL;
    player->pending_item_action = selection;
}

/* Starts the summoning action and picks a tile near the one ahead; with a monster carried, takes a second tile, not
 * the first. Returns 1 if found. */
s32 begin_familiar_summoning(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             DungeonItemEntry *item) {
    s16 candidate_x;
    s16 candidate_y;
    s16 checked_x;
    s16 checked_y;
    s16 reserve_or_found;
    s32 species_test;
    s32 direction_index;
    s32 shifted_found;
    s8 next_y;
    ActorRecord *child;

    reserve_or_found = 0;
    child = player->carried_or_pushed_object;
    player->actor.action_id = PLAYER_STATE_SUMMON_FAMILIAR;
    player->actor.action_phase = SUMMON_BEGIN;
    player->actor.action_callback.handler = NULL;
    /* BUG: after a lift that could not create its object, carried_or_pushed_object still holds
     * LIFT_TARGET_NOT_CREATED. The null test lets it through, and the species is read from address 0x14. */
    if (child != NULL) {
        /* The carried kind byte is -1 on a dropped-item body: read it signed. */
        species_test = (s8)child->creature.species;
        species_test = species_test > MONSTER_PLAYER;
        reserve_or_found = species_test;
    }
    clear_player_linked_action_flags();
    sprite->frameTable = familiar_summon_frames;
    set_sprite_animation_frame(sprite, familiar_summon_frames[VIEW_DIRECTION(player->actor.creature.facing)], 0,
                               PLAYER_SPRITE_SLOT);
    selected_item_record_alias.subject.item = item;
    direction_index = FACING_DIRECTION(player->actor.creature.facing);
    player->actor.creature.target_tile_x = sprite->tile_x + dir_step_x[direction_index];
    next_y = sprite->tile_y + dir_step_y[direction_index];
    player->actor.creature.target_tile_y = next_y;
    if (find_valid_nearby_position(NULL, player->actor.creature.target_tile_x, next_y, &candidate_x, &candidate_y) !=
        0) {
        if (reserve_or_found != 0) {
            set_tile_flags_or_count_occupant(candidate_x, candidate_y, TILE_BLOCKED);
            reserve_or_found = find_valid_nearby_position(NULL, player->actor.creature.target_tile_x,
                                                          player->actor.creature.target_tile_y, &checked_x, &checked_y);
            update_map_cell_flags_with_item_limit(candidate_x, candidate_y, TILE_BLOCKED);
            shifted_found = reserve_or_found << 16;
            if (shifted_found != 0) {
                player->actor.creature.target_tile_x = checked_x;
                player->actor.creature.target_tile_y = checked_y;
                return 1;
            }
            return 0;
        }
        player->actor.creature.target_tile_x = candidate_x;
        player->actor.creature.target_tile_y = candidate_y;
        return 1;
    }
    return 0;
}

/* Summons a familiar from the bag for a return or free request: loads and creates it, poses, then asks for its
 * removal and ends the turn. */
void update_familiar_summoning(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {

    u8 *animation_table;
    MonsterResourceSlot *load_slot;
    MonsterResourceSlot *spawn_slot;
    u32 familiar_state_flags;
    u16 hold_ticks;
    u16 sprite_flags;
    DungeonItemEntry *item;
    u32 state;
    u32 previous_state;
    ActorRecord *familiar;
    SpriteFrameState *familiar_sprite;
    ObjectPosition *familiar_position;

    state = body->action_phase;
    item = selected_item_record_alias.subject.item;
    switch (state) {
    case SUMMON_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = familiar_save_restore_frames;
        set_sprite_animation_frame(sprite, familiar_save_restore_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        sprite->flags |= SPRITE_UPLOAD_ALWAYS;
        create_familiar_deployment_effect_with_owner_state(body, position, sprite);
        create_familiar_deployment_overlay(body, position, sprite);
        previous_state = body->action_phase;
        body->action_phase = previous_state + 1;
        return;
    case SUMMON_REQUEST:
        load_slot = select_monster_resource_slot(item->subtype, MONSTER_SLOT_SUMMONED);
        if (load_slot == NULL) {
            previous_state = body->action_phase;
            body->action_phase = previous_state + 1;
            return;
        }
        loaded_entity_sprite_resource = queue_cd_resource(item->subtype);
        load_monster_code_module(item->subtype, load_slot, MONSTER_MODULE_QUEUE);
        entity_resource_read_complete = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &entity_resource_read_complete);
        previous_state = body->action_phase;
        body->action_phase = previous_state + 1;
        return;
    case SUMMON_UPLOAD:
        if (entity_resource_read_complete == 0) {
            return;
        }
        upload_resource_queue_tiles(state);
        previous_state = body->action_phase;
        body->action_phase = previous_state + 1;
        return;
    case SUMMON_CREATE:
        spawn_slot = select_monster_resource_slot(item->subtype, MONSTER_SLOT_SUMMONED);
        if (spawn_slot == NULL) {
            return;
        }
        map_familiar_spawn_variant_code(selected_item_record_alias.subject.item);
        familiar = load_monster_code_module(item->subtype, spawn_slot, MONSTER_MODULE_WAIT)(
            MONSTER_SPAWN_HELPER | MONSTER_SPAWN_READY, actor->creature.target_tile_x, actor->creature.target_tile_y,
            actor->creature.ground_height - 0x20);
        if (familiar != NULL) {
            actor->creature.target = familiar;
            familiar_record_slots[item->flags & FAMILIAR_RECORD_MASK] = familiar;
            familiar_sprite = NODE_HEADER(familiar)->sprite;
            familiar_sprite->scale_x = familiar_sprite->scale_y = ONE / 2;
            familiar_position = NODE_HEADER(familiar)->position;
            familiar_position->x.w.i = position->x.w.i;
            familiar_position->y.w.i = position->y.w.i;
            familiar_position->z.w.i = position->z.w.i - 16;
            init_monster_from_stats(familiar, familiar->creature.species);
            apply_actor_template_and_class(familiar, familiar->creature.species, item);
            familiar_state_flags = familiar->creature.state_flags;
            familiar_state_flags |= ACTOR_ARRIVE_PENDING;
            familiar_state_flags |= ACTOR_PLAYER_AWARE;
            familiar->creature.state_flags = familiar_state_flags;
            replay_actor_status_slots(familiar);
            play_sound_if_enabled(AUDIO_FAMILIAR_MAGIC);
            end_actor_status_effects(familiar, STATUS_BLIND);
            end_actor_status_effects(familiar, STATUS_SLEEP);
            if (familiar->creature.mp == 0) {
                familiar->creature.mp = 1;
            }
        }
        hold_ticks = 16;
        body->action_timer = hold_ticks;
        body->action_phase++;
        return;
    case SUMMON_HOLD:
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        sprite->frameTable = familiar_save_frames;
        set_sprite_animation_frame(sprite, familiar_save_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        previous_state = body->action_phase;
        body->action_phase = previous_state + 1;
        return;
    case SUMMON_END_POSE:
        sprite_flags = sprite->flags;
        if (!(sprite_flags & SPRITE_ANIM_DONE)) {
            return;
        }
        animation_table = player_wait_frames;
        sprite->flags = sprite_flags & ~SPRITE_UPLOAD_ALWAYS;
        sprite->frameTable = animation_table;
        set_sprite_animation_frame(sprite, animation_table[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        previous_state = body->action_phase;
        body->action_phase = previous_state + 1;
        return;
    case SUMMON_FINISH:
        if (actor->creature.target->creature.property_flags & ACTOR_MOTION_HELD) {
            return;
        }
        begin_familiar_removal_if_aware(body, position, sprite, item);
        body->action_callback.player_handler = handle_player_input;
        advance_party_turn_fractions(actor->creature.next_actor_header);
        advance_non_party_turn_fractions(actor->creature.next_actor_header);
        g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        return;
    }
}
