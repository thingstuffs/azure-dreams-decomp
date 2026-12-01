#include "dungeon/player/held_item_kind_data.h"
#include "shared/item_ids.h"
#include "common.h"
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

struct S_80098614_0;

#include "dungeon/data.h"
extern u8 player_carry_frames[8];

/* Check the item, report restrictions, and create an action object for the actor and target. */
void *begin_holding_item(void *actor, void *action, void *target, void *item)
{
    DungeonItemEntry *item_data;
    void *message;

    s32 held_word;
    ActorRecord *actor_state;
    register HeldItemAttachmentNode *result;
    void *message_id;
    ObjectPosition *primitive;
    HeldItemAttachment *state;
    void *text_cursor;

    actor_state = actor;
    if (item != &held_item_record && held_item_record.kind != ITEM_KIND_NONE) {
        message_id = get_unused_text_buffer();
        text_cursor = write_text_byte_and_advance(8, message_id);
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

    item_data = item;
    if (item_data->unk_03 & 0x20) {
        message_id = get_unused_text_buffer();
        text_cursor = write_text_byte_and_advance(8, message_id);
        if (item_data->unk_03 & 0x40) {
            play_sound_if_enabled(0x70A);
            text_cursor = append_item_name_with_value(item_data, text_cursor);
            message = dungeon_item_held_cursed_cannot_remove_tail_message;
            text_cursor = expand_text_control_codes(message, text_cursor);
            clear_byte_and_advance(text_cursor);
            display_text_with_fullwidth_adjustment(message_id);

            return 0;
        }

        text_cursor = append_item_name_with_value(item_data, text_cursor);
        text_cursor = expand_text_control_codes(dungeon_item_held_taken_off_tail_message, text_cursor);
        clear_byte_and_advance(text_cursor);
        display_text_with_fullwidth_adjustment(message_id);
        if (item_data->kind == ITEM_KIND_SHIELD) {
            change_equipped_item_and_notify(actor_state, item_data);
        } else {
            equip_item_and_update_status(actor_state, item_data);
        }
    }

    result = create_item_render_object(NODE_HEADER(actor), item, 0, 0, 0);
    if (result == 0) {
        return 0;
    }

    {
        s32 height;

        result->header.update_callback = update_held_item_attachment;
        primitive = result->header.position;
        primitive->x.w.i = (((SpriteFrameState *)target)->tile_x << 6) + 0x20;
        primitive->y.w.i = (((SpriteFrameState *)target)->tile_y << 6) + 0x20;
        height = ((u16)actor_state->ground_height);
        message = target;
        primitive->z.w.i = height - 0x30;

        state = &result->attachment;
        {
            s32 data_word;
            u8 *sound_table;
            PlayerRecord *player = (PlayerRecord *)actor;
            /* BYTES: Copy the packed item in one word, as in the carried slot. */
            data_word = *(s32 *)item;
            state->expiry_mode = 1;
            state->source_sprite = message;
            state->target_position = action;
            state->lifetime = 6;
            state->item_copy = data_word;
            player->held_item = item;
            held_word = *(s32 *)item;
            state->item = &held_item_record;
            player->actor.unk_8C.word = 0;
            player->unk_124 = NULL;
            *(s32 *)&held_item_record = held_word;
            player->actor.action_id = 0x1B;
            player->actor.action_phase = 0;
            sound_table = player_carry_frames;
            (*(void * *)((u8 *)message + 0x2C)) = sound_table;

            set_sprite_animation_frame(
                message,
                sound_table[((g_game_work.view.camera_rotation.parts.viewAngle + actor_state->facing + 0x100) >> 9) & 7],
                0,
                1);
            play_sound_if_enabled(0x511);
            actor_state->flags1C |= 0x100000;
            clear_item_slot(item);
        }
    }
    return result;

    return 0;
}
