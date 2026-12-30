#include "dungeon/player/held_item_kind_data.h"
#include "shared/item_ids.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/player/item.h"
#include "engine/graphics.h"
#include "dungeon/item/message.h"
#include "dungeon/actor/effect.h"
#include "dungeon/player.h"
#include "dungeon/player/state.h"
#include "dungeon/system.h"
#include "dungeon/item.h"

#include "dungeon/data.h"
#include "dungeon/player/familiar_frames.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/movement_limits.h"
#include "shared/audio_commands.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Start holding an item: take it off if equipped, move it to the held slot and begin the lift. Returns 0 if holding
 * another or if it is cursed on. */
ObjectNodeHeader *begin_holding_item(PlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite,
                                     DungeonItemEntry *item) {
    s32 item_word;
    void *message;

    s32 held_word;
    ActorRecord *actor_state;
    ObjectNodeHeader *held_item_node;
    void *message_start;
    ObjectPosition *item_position;
    HeldItemAttachment *attachment;
    void *text_cursor;

    actor_state = &player->actor;
    if (item != &held_item_record && held_item_record.kind != ITEM_KIND_NONE) {
        message_start = get_unused_text_buffer();
        text_cursor = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start);
        text_cursor = append_item_name_with_value(item, text_cursor);
        text_cursor = expand_text_control_codes(dungeon_item_hold_conflict_lead_message, text_cursor);
        text_cursor = append_item_name_with_value(&held_item_record, text_cursor);
        message = dungeon_item_held_tail_message;
print_message:
        text_cursor = expand_text_control_codes(message, text_cursor);
        clear_byte_and_advance(text_cursor);
        display_text_with_fullwidth_adjustment(message_start);

        return NULL;
    }

    if (item->flags & ITEM_IN_USE) {
        message_start = get_unused_text_buffer();
        text_cursor = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start);
        if (item->flags & ITEM_CURSED) {
            play_sound_if_enabled(AUDIO_CURSE);
            text_cursor = append_item_name_with_value(item, text_cursor);
            message = dungeon_item_held_cursed_cannot_remove_tail_message;
            text_cursor = expand_text_control_codes(message, text_cursor);
            clear_byte_and_advance(text_cursor);
            display_text_with_fullwidth_adjustment(message_start);

            return NULL;
        }

        text_cursor = append_item_name_with_value(item, text_cursor);
        text_cursor = expand_text_control_codes(dungeon_item_held_taken_off_tail_message, text_cursor);
        clear_byte_and_advance(text_cursor);
        display_text_with_fullwidth_adjustment(message_start);
        if (item->kind == ITEM_KIND_SHIELD) {
            equip_or_remove_shield(actor_state, item);
        } else {
            equip_or_remove_weapon(actor_state, item);
        }
    }

    held_item_node = create_item_render_object(&NODE_HEADER(player)->next, item, 0, 0, 0);
    if (held_item_node == NULL) {
        return NULL;
    }

    held_item_node->update_callback = update_held_item_attachment;
    item_position = held_item_node->position;
    item_position->x.w.i = tile_center(sprite->tile_x);
    item_position->y.w.i = tile_center(sprite->tile_y);
    item_position->z.w.i = actor_state->creature.ground_height - 48;

    attachment = NODE_BODY(held_item_node);
    /* BYTES: Copy the packed item in one word, as in the carried slot. */
    item_word = *(s32 *)item;
    attachment->expiry_mode = HELD_EXPIRE_CARRY;
    attachment->source_sprite = sprite;
    attachment->target_position = position;
    attachment->lifetime = 6;
    *(s32 *)&attachment->item_copy = item_word;
    player->action_item = item;
    held_word = *(s32 *)item;
    attachment->item = &held_item_record;
    player->actor.action_callback.handler = NULL;
    player->carried_or_pushed_object = NULL;
    *(s32 *)&held_item_record = held_word;
    player->actor.action_id = PLAYER_STATE_LIFT;
    player->actor.action_phase = PLAYER_LIFT_BEGIN;
    sprite->frameTable = player_carry_frames;

    set_sprite_animation_frame(
        sprite,
        player_carry_frames[VIEW_DIRECTION(actor_state->creature.facing)],
        0,
        PLAYER_SPRITE_SLOT);
    play_sound_if_enabled(AUDIO_PICK_UP);
    actor_state->creature.state_flags |= ACTOR_CARRYING;
    clear_item_slot(item);
    return held_item_node;

    return NULL;
}
