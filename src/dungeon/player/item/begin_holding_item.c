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

/* Check the item, report restrictions, and create an action object for the actor and sprite. */
ObjectNodeHeader *begin_holding_item(PlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite, DungeonItemEntry *item)
{
    s32 data_word;
    void *message;

    s32 held_word;
    ActorRecord *actor_state;
    ObjectNodeHeader *result;
    void *message_id;
    ObjectPosition *primitive;
    HeldItemAttachment *state;
    void *text_cursor;

    actor_state = &player->actor;
    if (item != &held_item_record && held_item_record.kind != ITEM_KIND_NONE) {
        message_id = get_unused_text_buffer();
        text_cursor = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_id);
        text_cursor = append_item_name_with_value(item, text_cursor);
        text_cursor = expand_text_control_codes(dungeon_item_hold_conflict_lead_message, text_cursor);
        text_cursor = append_item_name_with_value(&held_item_record, text_cursor);
        message = dungeon_item_held_tail_message;
print_message:
        text_cursor = expand_text_control_codes(message, text_cursor);
        clear_byte_and_advance(text_cursor);
        display_text_with_fullwidth_adjustment(message_id);

        return 0;
    }

    if (item->flags & ITEM_IN_USE) {
        message_id = get_unused_text_buffer();
        text_cursor = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_id);
        if (item->flags & ITEM_CURSED) {
            play_sound_if_enabled(AUDIO_CURSE);
            text_cursor = append_item_name_with_value(item, text_cursor);
            message = dungeon_item_held_cursed_cannot_remove_tail_message;
            text_cursor = expand_text_control_codes(message, text_cursor);
            clear_byte_and_advance(text_cursor);
            display_text_with_fullwidth_adjustment(message_id);

            return 0;
        }

        text_cursor = append_item_name_with_value(item, text_cursor);
        text_cursor = expand_text_control_codes(dungeon_item_held_taken_off_tail_message, text_cursor);
        clear_byte_and_advance(text_cursor);
        display_text_with_fullwidth_adjustment(message_id);
        if (item->kind == ITEM_KIND_SHIELD) {
            equip_or_remove_shield(actor_state, item);
        } else {
            equip_or_remove_weapon(actor_state, item);
        }
    }

    result = create_item_render_object(&NODE_HEADER(player)->next, item, 0, 0, 0);
    if (result == 0) {
        return 0;
    }

    result->update_callback = update_held_item_attachment;
    primitive = result->position;
    primitive->x.w.i = tile_center(sprite->tile_x);
    primitive->y.w.i = tile_center(sprite->tile_y);
    primitive->z.w.i = actor_state->creature.ground_height - 0x30;

    state = NODE_BODY(result);
    /* BYTES: Copy the packed item in one word, as in the carried slot. */
    data_word = *(s32 *)item;
    state->expiry_mode = 1;
    state->source_sprite = sprite;
    state->target_position = position;
    state->lifetime = 6;
    *(s32 *)&state->item_copy = data_word;
    player->held_item = item;
    held_word = *(s32 *)item;
    state->item = &held_item_record;
    player->actor.action_callback.handler = 0;
    player->carried_or_pushed_object = NULL;
    *(s32 *)&held_item_record = held_word;
    player->actor.action_id = PLAYER_STATE_LIFT;
    player->actor.action_phase = 0;
    sprite->frameTable = player_carry_frames;

    set_sprite_animation_frame(
        sprite,
        player_carry_frames[VIEW_DIRECTION(actor_state->creature.facing)],
        0,
        1);
    play_sound_if_enabled(AUDIO_PICK_UP);
    actor_state->creature.state_flags |= ACTOR_CARRYING;
    clear_item_slot(item);
    return result;

    return 0;
}
