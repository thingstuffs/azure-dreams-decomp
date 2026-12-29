#include "shared/sprite_part_command.h"
#include "dungeon/effect.h"
#include "dungeon/effect/popup_body.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/menu.h"
#include "sdk/libc.h"
#include "engine/node/allocation.h"

#include "engine/text.h"
#include "engine/util.h"

/* Creates and positions a text object showing a formatted value or preset message. */
void *create_actor_value_popup(s32 flags_or_letter, ActorRecord *actor, s16 value, u16 callback_mode) {
    char text_buffer[16];
    void *callback;
    s16 glyph_or_index;
    s16 callback_bits;
    s32 callback_kind;
    s32 amount_or_digits;
    s32 kind_or_percent;
    s16 text_style;
    u16 saved_flags;
    s16 saved_value;
    ObjectNodeHeader *object;
    char *text_cursor;
    u16 anchor_x;
    u16 anchor_y;
    u16 anchor_z;
    ObjectPosition *position;
    SpriteFrameState *text_link;
    SpritePartTexture *last_glyph_record;
    void *glyphs;
    SpritePartTexture *text;
    ActorValuePopup *popup;
    void *new_object;
    ObjectNodeHeader *source_object;
    ObjectPosition *source_position;
    ObjectPosition *anchor;

    new_object = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
    saved_flags = flags_or_letter;
    object = new_object;
    saved_value = value;
    if (object != NULL) {
        position = object->position;
        text_link = object->sprite;
        source_object = NODE_HEADER(actor);
        popup = NODE_BODY(object);
        popup->fade.owner = source_object;
        source_position = source_object->position;
        popup->fade.anchor_position = source_position;
        anchor_x = source_position->x.w.i;
        position->x.w.i = anchor_x;
        anchor = popup->fade.anchor_position;
        popup->fade.anchor_x = anchor_x;
        anchor_y = anchor->y.w.i;
        position->y.w.i = anchor_y;
        text_style = flags_or_letter & 0xF;
        popup->fade.anchor_y = anchor_y;
        anchor_z = popup->fade.anchor_position->z.w.i;
        position->z.w.i = anchor_z;
        popup->fade.anchor_z = anchor_z;
        text_link->source = popup->glyphs;
        text = text_link->source;
        text_link->depth_bias = 0x20;
        if (flags_or_letter & POPUP_FLASHING) {
            popup->fade.flashing = 1;
        }
        kind_or_percent = flags_or_letter & 0xF0;
        /*
         * BUG: large EXP becomes a negative s16 and indexes message pointers, causing the reported EXP crash
         * or MISS!! text. Format EXP as unsigned first.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        amount_or_digits = value;
        if (amount_or_digits >= 0) {
            flags_or_letter = 'P';
            text_cursor = text_buffer;
            switch (kind_or_percent) {
            case POPUP_HP_RESTORED:
                glyph_or_index = 0x7F;
                text_buffer[0] = glyph_or_index;
                text_cursor = text_buffer + 1;
                break;
            case 0x20:
                glyph_or_index = 0x80;
                text_buffer[0] = glyph_or_index;
                text_cursor = text_buffer + 1;
                break;
            /*
             * BUG: cases 0x30 and 0x50 leave text_cursor on their prefix, so the decimal formatter overwrites
             * the plus sign or stat glyph. Both should advance past the prefix as the sibling cases do.
             */
            case 0x30:
                text_buffer[0] = '+';
                break;
            case 0x40:
                glyph_or_index = '-';
                text_buffer[0] = glyph_or_index;
                text_cursor = text_buffer + 1;
                break;
            case POPUP_STAT_HALVED:
                text_buffer[0] = 0x81;
                break;
            case 0x60:
                text_buffer[0] = 0x82;
                text_cursor = text_buffer + 1;
                break;
            case POPUP_EXPERIENCE:
                uint_to_dec_str(amount_or_digits, text_cursor);
                text_cursor += strlen(text_cursor);
                *text_cursor++ = 'E';
                *text_cursor++ = 'X';
                *text_cursor++ = flags_or_letter;
                *text_cursor++ = 0;
                build_positioned_text_glyphs(text, text_buffer, text_style);
                break;
            case POPUP_PERCENT:
                text_buffer[0] = ' ';
                kind_or_percent = amount_or_digits;
                amount_or_digits = (s32)(text_buffer + 1);
                /* BYTES: A text pointer of its own changes the registers of the whole routine. */
                format_int_space_padded(kind_or_percent, 3, (u8 *)amount_or_digits);
                text_cursor = text_buffer + 6;
                text_buffer[4] = '%';
                text_buffer[5] = 0;
                build_positioned_text_glyphs(text, text_buffer, text_style);
                break;
            case POPUP_GOLD:
                format_int_space_padded(amount_or_digits, 4, text_cursor);
                text_cursor = text_buffer + 6;
                text_buffer[4] = 'G';
                text_buffer[5] = 0;
                build_positioned_text_glyphs(text, text_buffer, text_style);
                break;
            default:
                break;
            }
            if ((saved_flags & 0xF0) < 0x80U) {
                format_int_space_padded(saved_value, 3, text_cursor);
                build_positioned_text_glyphs(text, text_buffer, text_style);
            }
        } else {
            glyph_or_index = ~value;
            if (glyph_or_index > 0) {
                popup->fade.start_delay = 0x18;
            }
            build_positioned_text_glyphs(text, value_popup_label_texts[glyph_or_index], text_style);
        }
        callback_bits = callback_mode;
        callback_kind = callback_bits;
        if (callback_kind == 1) {
            callback = &update_value_popup_shrinking_out;
            (object->update_callback) = callback;
            last_glyph_record = find_record_list_end(text);
            glyphs = popup->glyphs;
        } else {
            callback = &update_value_popup_fading_out;
            (object->update_callback) = callback;
            last_glyph_record = find_record_list_end(text);
            glyphs = popup->glyphs;
        }
        offset_record_coordinates(glyphs, 0x80 - ((last_glyph_record->offset_x + 0x88) / 2),
            (s16) ((0 - popup->glyphs[0].offset_y) - 4));
        or_record_list_halfword_flags(glyphs, BLEND_ADD);
    }
    return object;
}
