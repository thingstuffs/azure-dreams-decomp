#include "engine/graphics.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/player/input.h"
#include "dungeon/menu/state.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/item/message.h"
#include "shared/dungeon_actor_callbacks.h"
#include "shared/object_links.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/callback.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/actor/sprite_resource_completion_data.h"
#include "dungeon/item/monster_resource_slots_g00325.h"
#include "shared/slus_cd_callback.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/player/state.h"
#include "dungeon/player.h"
#include "dungeon/player/object.h"
#include "engine/entity.h"
#include "engine/texture.h"
#include "dungeon/data.h"
#include "dungeon/actor/entity_resource_read_complete.h"


#include "dungeon/player/object/action_state.h"
#include "dungeon/item.h"
#include "dungeon/level.h"
#include "slus.h"
#include "dungeon/system.h"
#include "dungeon/player/familiar_record.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"
#include "engine/cd_commands.h"

struct Entity;



/* Advances the object replacement sequence, including animation, messages, and cleanup. */
void update_familiar_deployment_change(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {

    u8 *remove_text;
    u8 *create_text;
    void *remove_message;
    void *load_id;
    void *create_id;
    s32 object_flags;
    s32 cleanup_slot;
    u8 *create_message;
    u16 start_ticks;
    u16 entity_flags;
    s16 selected_slot;
    s32 object_slot;
    ActorRecord **familiar_slot;
    u8 next_state;
    ActorRecord *new_object;
    ActorRecord *selected_object;
    ActorRecord *old_object;
    ActorRecord *removed_object;
    SpriteFrameState *object_scale;
    ObjectPosition *object_position;
    void *message_text;
    DungeonItemEntry **selected_item;

    switch (player->actor.action_phase) {
    case FAMILIAR_CHANGE_BEGIN:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        sprite->frameTable = familiar_save_restore_frames;
        set_sprite_animation_frame(sprite, familiar_save_restore_frames[VIEW_DIRECTION(actor->creature.facing)], 0, 1);
        create_familiar_deployment_effect_with_owner_state(&player->actor, position, sprite);
        create_familiar_deployment_overlay(&player->actor, position, sprite);
        entity_flags = sprite->flags;
        familiar_removed_during_change = 0;
        sprite->flags = entity_flags | SPRITE_UPLOAD_ALWAYS;
        player->actor.action_timer = 0x10;
        selected_slot = actor->creature.action_param;
        selected_object = player->actor.tail.player.familiars[selected_slot];
        familiar_deployment_slot = selected_slot;
        actor->creature.target = selected_object;
        player->actor.action_phase++;
        return;
    case FAMILIAR_CHANGE_RECALL:
        start_ticks = --player->actor.action_timer;
        if ((start_ticks << 0x10) > 0) {
            return;
        }
        if (actor->creature.target != NULL) {
            store_recalled_familiar(player, position, sprite, actor);
            player->actor.action_phase++;
            return;
        }
        next_state = player->actor.action_phase + 2;
        break;
    case FAMILIAR_CHANGE_MESSAGE:
        if (!(actor->creature.target->creature.state_flags & ACTOR_SHRINK_DONE)) {
            return;
        }
        message_text = get_unused_text_buffer();
        remove_message = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_text);
        if (familiar_deployment_slot != 0) {
            remove_text = dungeon_familiar_blue_collar_label_message;
        } else {
            remove_text = dungeon_familiar_red_collar_label_message;
        }
        clear_byte_and_advance(expand_text_control_codes(dungeon_familiar_returned_to_bag_tail_message, append_entity_display_text(actor->creature.target,
            expand_text_control_codes(remove_text, remove_message))));
        display_text_with_fullwidth_adjustment(message_text);
        old_object = actor->creature.target;
        familiar_removed_during_change = 1;
        mark_linked_manoevas_to_leave(old_object);
        player->actor.tail.player.familiars[familiar_deployment_slot] = 0;
        decrement_monster_entry_count(actor->creature.target->creature.species, MONSTER_SLOT_FAMILIAR);
        unlink_entity_node(actor->creature.target);
        removed_object = actor->creature.target;
        NODE_MARK_REMOVE(removed_object);
        if (selected_item_record_alias.subject.item == NULL) {
            player->actor.action_timer = 0;
            next_state = player->actor.action_phase + 4;
            break;
        }
        player->actor.action_phase++;
        return;
    case FAMILIAR_CHANGE_LOAD:
        if (has_pending_dungeon_activity(0) != 0) {
            return;
        }
        selected_item = &selected_item_record_alias.subject.item;
        load_id = find_or_retain_sprite_resource_slot((*selected_item)->subtype, MONSTER_SLOT_FAMILIAR);
        if (load_id != 0) {
            loaded_entity_sprite_resource = begin_sprite_resource_load((*selected_item)->subtype, &sprite_resource_completion_flag);
            load_monster_code_module((*selected_item)->subtype, load_id, 0);
            entity_resource_read_complete = 0;
            Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &entity_resource_read_complete);
        }
        player->actor.action_phase++;
        return;
    case FAMILIAR_CHANGE_UPLOAD:
        if (entity_resource_read_complete == 0) {
            return;
        }
        if (loaded_entity_sprite_resource != 0) {
            register_and_upload_sprite_resource(selected_item_record_alias.subject.item->subtype, loaded_entity_sprite_resource);
        }
        player->actor.action_phase++;
        return;
    case FAMILIAR_CHANGE_CREATE:
        selected_item = &selected_item_record_alias.subject.item;
        create_id = find_or_retain_sprite_resource_slot((*selected_item)->subtype, MONSTER_SLOT_FAMILIAR);
        if (create_id != 0) {
            map_familiar_spawn_variant_code(*selected_item);
            new_object = load_monster_code_module((*selected_item)->subtype, create_id, 1)(MONSTER_SPAWN_FAMILIAR,
                actor->creature.target_tile_x, actor->creature.target_tile_y,
                actor->creature.ground_height - 0x20);
            if (new_object != NULL) {
                familiar_slot = &player->actor.tail.player.familiars[familiar_deployment_slot];
                *familiar_slot = new_object;
                familiar_record_slots[(*selected_item)->flags & FAMILIAR_RECORD_MASK] = new_object;
                object_scale = NODE_HEADER(new_object)->sprite;
                object_scale->scale_x = object_scale->scale_y = ONE / 2;
                object_position = NODE_HEADER(new_object)->position;
                object_position->x.w.i = position->x.w.i;
                object_position->y.w.i = position->y.w.i;
                object_position->z.w.i = position->z.w.i - 0x10;
                func_80042640(new_object, new_object->creature.species);
                apply_actor_template_and_class(new_object, new_object->creature.species, *selected_item);
                object_flags = new_object->creature.state_flags;
                object_slot = familiar_deployment_slot;
                new_object->creature.state_flags = object_flags | ACTOR_ARRIVE_PENDING;
                player->familiar_items[object_slot] = selected_item_record_alias.subject.item;
                selected_item_record_alias.subject.item->flags |= ITEM_IN_USE;
                message_text = get_unused_text_buffer();
                create_message = message_text;
                if (familiar_removed_during_change == 0) {
                    create_message = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, create_message);
                }
                if (familiar_deployment_slot != 0) {
                    create_text = dungeon_familiar_blue_collar_label_message;
                } else {
                    create_text = dungeon_familiar_red_collar_label_message;
                }
                clear_byte_and_advance(expand_text_control_codes(dungeon_familiar_taken_out_tail_message, append_entity_display_text(new_object, expand_text_control_codes(create_text,
                    create_message))));
                display_text_with_fullwidth_adjustment(message_text);
                cleanup_slot = familiar_deployment_slot;
                familiar_hp_regen_accumulators[cleanup_slot] = 0;
                retain_spawn_resource(selected_item_record_alias.subject.item->subtype, MONSTER_SLOT_FAMILIAR);
                replay_actor_status_slots(new_object);
                play_sound_if_enabled(AUDIO_FAMILIAR_MAGIC);
            }
        }
        next_state = player->actor.action_phase;
        start_ticks = 0x10;
        player->actor.action_timer = start_ticks;
        next_state++;
        break;
    case FAMILIAR_CHANGE_HOLD:
        player->actor.action_timer--;
        if (player->actor.action_timer > 0) {
            return;
        }
        sprite->frameTable = familiar_save_frames;
        set_sprite_animation_frame(sprite, familiar_save_frames[VIEW_DIRECTION(actor->creature.facing)], 0, 1);
        player->actor.action_phase++;
        return;
    case FAMILIAR_CHANGE_FINISH:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        player->actor.action_callback.player_handler = handle_player_input;
        advance_party_turn_fractions(actor->creature.next_actor_header);
        advance_non_party_turn_fractions(actor->creature.next_actor_header);
        g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        sprite->flags &= ~SPRITE_UPLOAD_ALWAYS;
    /* fallthrough */
    case FAMILIAR_CHANGE_STEP:
        player->actor.action_phase++;
        return;
    case FAMILIAR_CHANGE_DONE:
    default:
        return;
    }
    player->actor.action_phase = next_state;
}
