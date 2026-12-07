#include "dungeon/menu.h"
#include "dungeon/menu/panel_callbacks.h"
#include "dungeon/data.h"
#include "dungeon/player/held_item_kind_data.h"
#include "engine/audio/sequence.h"
#include "dungeon/item/message.h"
#include "shared/dungeon_item_entries.h"
#include "engine/menu.h"
#include "engine/scene.h"
/* One native TU; source order follows the complete ledger cohort. */
#include "dungeon/menu/panel.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "shared/entity_height_offsets.h"
#include "common.h"
#include "shared/object_node.h"
#include "sdk/libc.h"
#include "slus.h"
#include "slus/display_commands.h"
#include "engine/text.h"
#include "engine/node/allocation.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "dungeon/actor/position.h"
#include "engine/util.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/data.h"

extern M2C_UNK actor_status_panel_frame_records;
/* Creates an entity panel with numeric labels, centered text, and a shaded background. */
void *create_actor_status_panel(ActorRecord *owner)
{
    s8 text_buf[16];
    s32 prim_index;
    s32 prim_flags;
    s32 count_or_color;
    s32 blue_color;
    s32 color_or_addr;
    s32 vertex_color;
    s32 text_width;
    u8 *text_addr;
    u8 *text_addr_2;
    s32 red_color;
    s32 red_color_2;
    u16 text_id;
    ObjectPosition *owner_pos;
    ObjectPosition *panel_pos;
    void *digits;
    void *prim;
    ActorStatusPanel *panel_data;
    s32 *color_ptr;
    ActorRecord *entity;
    ObjectNodeHeader *panel;
    SpriteFrameState *transform;
    entity = owner;
    panel = (ObjectNodeHeader *)allocate_list_node(0x12, &scene_object_list_anchor.next);
    if (panel != 0) {
        color_or_addr = 0x808080;
        transform = panel->sprite;
        panel_pos = panel->position;
        transform->scale_x = 0x1000;
        transform->scale_y = 0x1000;
        transform->color.word = color_or_addr;
        transform->angle_y = 0xFC00;
        owner_pos = NODE_HEADER(entity)->position;
        panel_pos->x.w.i = owner_pos->x.w.i;
        panel_pos->y.w.i = owner_pos->y.w.i;
        panel_pos->z.w.i = (s16) (owner_pos->z.w.i
            - (entity_height_offsets[entity->species] + 0x50));
        panel->update_callback = update_attached_effect_position;
        register_node(panel, transform_linked_quad_batches);
        panel_data = NODE_BODY(panel);
        panel_data->actor = entity;
        panel_data->command_list = panel_data->commands;
        panel_data->tint_list = panel_data->tints;
        /* BYTES: The first command pointer is stored through the node base. A pointer to the body used here changes the generated code. */
        ((ActorStatusPanel *)NODE_BODY(panel))->commands[0] = &actor_status_panel_frame_records;
        /* BYTES: The first tint is stored through the node base. A pointer to the body used here changes the generated code. */
        ((ActorStatusPanel *)NODE_BODY(panel))->tints[0].word = color_or_addr;
        prim = allocate_text_record_buffer();
        panel_data->text_buffers[0] = prim;
        if (prim != 0) {
            s32 child_position;
            count_or_color = 3;
            {
                s32 text_style;
                s32 text_style_2;
                text_style_2 = 9;
                text_buf[2] = text_style_2;
                text_buf[0] = text_style_2;
                text_style = 0x38;
                digits = &text_buf[4];
                text_buf[3] = text_style;
                text_buf[1] = text_style;
            }
            format_int_space_padded(entity->hp, count_or_color, digits);
            /* BYTES: The hp digit record pointer is stored through the node base. A pointer to the body used here changes the generated code. */
            *((s32 *) (((s8 *) panel) + 0x74)) = build_positioned_text_glyphs(prim, text_buf, 0);
            offset_record_coordinates(prim, 8, ((s32) (0 - (((s32) ((*((u8 *) (((s8 *) prim) + 3))) << 0x18)) >> 8))) >> 0x10);
            set_record_flags_and_negate_x(prim, 8);
            prim += 0x24;
            /* BYTES: The second tint is stored through the node base. A pointer to the body used here changes the generated code. */
            ((ActorStatusPanel *)NODE_BODY(panel))->tints[1].word = color_or_addr;
            format_int_space_padded(entity->mp, 3, digits);
            /* BYTES: The mp digit record pointer is stored through the node base. A pointer to the body used here changes the generated code. */
            *((s32 *) (((s8 *) panel) + 0x78)) = build_positioned_text_glyphs(prim, text_buf, 0);
            offset_record_coordinates(prim, 8, (s32) ((s16) ((0 - ((s8) (*((u8 *) (((s8 *) prim) + 3))))) + 8)));
            set_record_flags_and_negate_x(prim, 8);
            prim += 0x24;
            /* BYTES: The third tint is stored through the node base. A pointer to the body used here changes the generated code. */
            ((ActorStatusPanel *)NODE_BODY(panel))->tints[2].word = color_or_addr;
            text_id = entity->action_flags;
            color_ptr = &panel_data->tints[3].word;
            if (text_id & 0x8000) {
                /* BYTES: The action text record pointer is stored through the node base (joint trial of both stores). A pointer to the body used here changes the generated code. */
                *((s32 *) (((s8 *) panel) + 0x7C)) = decode_fullwidth_text(prim, dungeon_menu_text_entries[text_id & 0x3FFF] + 1, 0);
                text_addr = dungeon_menu_text_entries[entity->action_flags & 0x3FFF];
                prim_index = 4;
                text_width = strlen(text_addr + 1);
    
            }
            else {
                u8 **text_table = dungeon_menu_text_entries;
                /* BYTES: The action text record pointer is stored through the node base (joint trial of both stores). A pointer to the body used here changes the generated code. */
                *((s32 *) (((s8 *) panel) + 0x7C)) = decode_fullwidth_text(prim, text_table[4] + 1, 0);
                text_addr_2 = text_table[4];
                prim_index = 4;
                text_width = strlen(text_addr_2 + 1);
            }
            text_width *= 4;
                offset_record_coordinates(prim, (s16) ((((s32) (0x20 - text_width)) >> 1) + 0x80),
                    (s32) ((s16) ((0 - ((s8) (*((u8 *) (((s8 *) prim) + 3))))) + 0x11)));
                set_record_flags_and_negate_x(prim, 8);
                prim += 0x30;
            *color_ptr = 0x808080;
            panel_data->commands[prim_index] = prim;
            {
                ShadedQuadCommand *quad = (ShadedQuadCommand *)prim;
                quad->command.code = 0x38U;
                quad->command.x = -2;
                quad->command.y = -2;
                quad->command.pad_08[1] = 0;
                quad->command.pad_08[0] = 0;
                quad->command.height = 0x24;
                quad->command.width = 0x24;
                prim_flags = 0xC0;
                quad->command.flags = prim_flags;
                count_or_color = 0x202020;
                blue_color = 0x402020;
                child_position = 0x204020;
                red_color = 0x200000;
                panel_data->box_colors[0] = count_or_color;
                red_color |= 0x2040;
                panel_data->box_colors[1] = blue_color;
                panel_data->box_colors[2] = child_position;
                panel_data->box_colors[3] = red_color;
                vertex_color = panel_data->box_colors[0];
                quad->command.color = vertex_color;
                vertex_color = panel_data->box_colors[1];
                quad->colors.vertex1_color = vertex_color;
                vertex_color = panel_data->box_colors[2];
                prim_index++;
                quad->colors.vertex2_color = vertex_color;
                red_color_2 = panel_data->box_colors[3];
                vertex_color = quad->command.code | 2;
                quad->command.code = vertex_color;
                quad->colors.vertex3_color = red_color_2;
            }
            prim += sizeof(ShadedQuadCommand);
            panel_data->commands[prim_index] = prim;
            {
                DrawModeCommand *draw_mode = (DrawModeCommand *)prim;
                draw_mode->opcode = 0x81;
                draw_mode->tpage = 0x40;
                draw_mode->dither = 0;
                draw_mode->flags = prim_flags;
            }
        }
    }
    return panel;
}


/*
 * Allocates an unflagged object node and returns its data address at offset 0x20, or zero if
 * allocation fails.
 */
u8 *allocate_text_record_buffer(void) {
    ObjectNodeHeader *value;
    u8 *adjusted_value;

    value = allocate_flagged_object_node(0);
    adjusted_value = 0;
    if (value != 0) {
        adjusted_value = NODE_BODY(value);
    }
    return adjusted_value;
}

/* Offset the two coordinate bytes in each record through the end marker. */
void offset_record_coordinates(u8 *record, s32 x_offset, s32 y_offset) {
    u8 *record_y;

    while (1) {
        record_y = record + 3;
        record_y[-1] += x_offset;
        record_y[0] += y_offset;
        if (*(s8 *)record < 0) {
            break;
        }
        record += 0xC;
    }
}

/* Set record flags and negate each x coordinate when flag 4 is set. */
void set_record_flags_and_negate_x(u8 *record, s32 flags) {
    s32 record_flags = flags;
    u8 *record_x;
    flags &= 4;
    record_x = record + 2;

    for (;;) {
        record[0] = (u8)(record[0] | record_flags);
        if (flags != 0) {
            record_x[0] = (u8)(0 - record_x[0]);
        }
        if ((s8)record[0] < 0) {
            return;
        }
        record_x += 0xc;
        record += 0xc;
    }
}
/* Stamps one 16-bit value into every entry of a 12-byte record list.
 *
 * The list is walked from `list` in 12-byte steps; each entry's halfword at +6 is
 * overwritten, and the walk stops after the entry whose signed lead byte is negative
 * (the terminator is stamped too -- the store is unconditional, the test is not).
 *
 * family_delay_slot fixture - dungeon row at foff 0xCBC4C, 8 words.
 *
 * The row's rowbase record already fires: true link base 0x800B13AC (PROVEN
 * region xfer_dungeon_A3000), so owner decision B applies -- this TU defines
 * set_record_list_value and must never spell the synthetic row name anywhere in the
 * file (the collect/frontier naming screen,
 * matches on the raw text, comments included; the gate refuses the TU either
 * way).  Retail word 4 is `j 0x800B13AC` -- a jump to the function's OWN first
 * instruction, i.e. a LOOP BACK-EDGE, not a tail call.  The census candidate
 * modelled it as a self-recursive call `set_record_list_value()` (a fake zero-arg
 * extern that happens to name the function's own true address); maspsx LEAD 22
 * SHAPE A then flipped the jal to j and LEAD 19 elided the frame, reproducing
 * 7 of 8 words -- but a CALL's delay slot can never receive the loop induction
 * step, so word 5 stayed `nop` where retail has `addiu $a0,$a0,12`.
 *
 * Written as the loop it is, gcc's dbr fills the back-edge slot itself and the
 * leaf needs no frame at all -- no maspsx lever involved.
 *
 * 2026-09-22: the baseline audit's LABEL_AS_CALL site for this row targets the row's
 * OWN base, so census.live_sites was reading this file's definition header as a call of
 * itself and held the row at L0 long after the scaffolding was gone; fixed in
 * tools/census.py (DEF_HEADER_RE).  The C below has not changed since it was proven.
 *
 * Score with (the row identity is the synthetic name, which belongs on the
 * COMMAND LINE, never inside the TU):
 *   work/g3/overlay_func_compare.py --overlay dungeon --foff 0xCBC4C \
 *     --func "$(printf 'func_800%s' ABC4C)" \
 *     --c-file <this file> --match-config 2.7.2 \
 *     --container work/s3_splat/extract/DUNGEON_DUNGEON.BIN
 * -> MATCH ... size=32 words_off=0
 */

/*
 * Writes the halfword at offset 6 in each 12-byte record, including the terminating record whose
 * signed tag is negative.
 */
void set_record_list_value(void *list, s16 value) {
    for (;;) {
        s32 tag = *(s8 *)list;
        *(s16 *)((u8 *)list + 6) = value;
        if (tag < 0) {
            return;
        }
        list = (u8 *)list + 12;
    }
}

/* Applies a flag mask to each record through the terminal record. */
void or_record_list_halfword_flags(void *record, s32 flag_mask) {
    u16 *flags;

    for (;;) {
        flags = (u16 *)((u8 *)record + 4);
        *flags = (u16)(*flags | flag_mask);
        if (*(s8 *)record < 0) {
            return;
        }
        record = (u8 *)record + 12;
    }
}

/* Set flags in the second byte of each record through the end marker. */
void or_flags_into_record_list(u8 *record, s32 flags) {
    for (;;) {
        record[1] = record[1] | flags;
        if ((s8)record[0] < 0) {
            return;
        }
        record += 12;
    }
}

/* Copy records through the end marker and return the next destination slot. */
void *copy_record_list(void *dest, void *src) {
    void *src_tail = src + 8;
    void *dest_tail = dest + 8;

    do {
        *(s32 *)dest = *(s32 *)src;
        *(s32 *)(dest + 4) = *(s32 *)(src + 4);
        *(s32 *)(dest + 8) = *(s32 *)(src + 8);
        dest += 0xC;
        if (*(s8 *)src < 0) {
            return dest;
        }
        dest_tail += 0xC;
        src_tail += 0xC;
        src += 0xC;
    } while (1);
}

/* Find the first record with its end marker set. */
s8 *find_record_list_end(s8 *record) {
    if (*record >= 0) {
        record += 0xC;
        while (*record >= 0) {
            record += 0xC;
        }
    }
    return record;
}
#include "shared/entity.h"
#include "shared/record_ptrs.h"

/* Returns whether the player record's selected_familiar is zero. */
s32 check_global_record_field_zero(void) {
    return ((PlayerRecord *)dungeon_actor_ring_anchor)->selected_familiar == 0;
}


/* Returns whether held_item_kind_alias is zero. */
s32 is_no_item_held(void) {
    return held_item_kind_alias == 0;
}

/* Return whether the player record's action_id differs from 0x29. */
s32 check_current_record_value_not_29(void) {
    return dungeon_actor_ring_anchor->action_id != 0x29;
}
#include "shared/object_flags.h"

#include "dungeon/menu/panel_callbacks.h"

enum HudFadeState {
    HUD_FADE_IN = 0,
    HUD_FADE_HOLD = 1,
    HUD_FADE_OUT = 2,
};

extern void func_8004E994(void *object);

/* Updates effect scale and brightness, then releases its objects when fading out ends. */
void update_fading_effect_scale(FloatingNumberWidget *effect, ObjectPosition *unused, SpriteFrameState *render_arg)
{
    struct { u8 *cursor; } cleanup = {(u8 *)effect};
    SpriteFrameState *sprite = render_arg;
    hud_fade_predicate_fn *dispatch_table;
    s32 dispatch_entry;
    s16 state;

    dispatch_table = hud_widget_fade_predicates;
    dispatch_entry = effect->dismiss_predicate_id;
    dispatch_entry = (u32)&dispatch_table[dispatch_entry];

    if ((*(hud_fade_predicate_fn *)dispatch_entry)() != 0 &&
        effect->fade_state < HUD_FADE_OUT) {
        effect->fade_steps = 4;
        effect->fade_state = HUD_FADE_OUT;
    }

    state = effect->fade_state;
    switch (state) {
    case HUD_FADE_HOLD:
        return;
    case HUD_FADE_IN:
        {
            s16 steps;
            s16 countdown = effect->fade_in_delay;
            u16 countdown_value = effect->fade_in_delay;

            if (countdown != 0) {
                countdown_value -= 1;
                effect->fade_in_delay = countdown_value;
                return;
            }

            steps = effect->fade_steps;
            if (steps == 0) {
                return;
            }

            {
                u16 scale = sprite->scale_y;
                sprite->scale_y = scale + (0x1000 - scale) / steps;
            }

            {
                u8 brightness = sprite->color.c.b;
                steps = effect->fade_steps;
                brightness += (0x80 - brightness) / steps;
                sprite->color.c.b = brightness;
                sprite->color.c.g = brightness;
                sprite->color.c.r = brightness;
            }

            {
                s16 remaining_steps = effect->fade_steps - 1;
                effect->fade_steps = remaining_steps;
                if ((s16)remaining_steps != 0) {
                    return;
                }
            }

            sprite->scale_y = 0x1000;
            sprite->color.word = 0x00808080;
            effect->fade_state = effect->fade_state + 1;
            return;
        }

    case HUD_FADE_OUT:
        {
            s16 steps;
            steps = effect->fade_steps;
            if (steps != 0) {
                u16 scale = sprite->scale_y;
                sprite->scale_y = scale + (-(s32)scale / steps);

                {
                    u8 brightness = sprite->color.c.b;
                    steps = effect->fade_steps;
                    brightness += (-(s32)brightness / steps);
                    sprite->color.c.b = brightness;
                    sprite->color.c.g = brightness;
                    sprite->color.c.r = brightness;
                }
            }

            {
                u16 remaining_steps = effect->fade_steps - 1;
                effect->fade_steps = remaining_steps;
                if ((s16)remaining_steps > 0) {
                    return;
                }
            }

            /* Walk the tagged slots from the widget body while retaining the cleanup call order. */
            cleanup.cursor = (u8 *)effect;
            for (;;) {
                void *object = *(void **)(cleanup.cursor + ((u8 *)effect->slots - (u8 *)effect));

                if ((s32)(long)object > 0) {
                    cleanup.cursor += sizeof(effect->slots[0]);
                    func_8004E994(object);
                    continue;
                }
                cleanup.cursor += sizeof(effect->slots[0]);
                if (object == (void *)0) {
                    break;
                }
            }

            {
                s32 slot_index = 0;
                for (; slot_index < 4; slot_index++) {
                    void *object = effect->text_buffers[slot_index];

                    if (object != (void *)0) {
                        NODE_HEADER(object)->flags |= 0x8000;
                        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                    }
                }
            }
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }
    }
}

#ifndef NULL
#define NULL 0
#endif





/* Build the floating label widget with an optional icon, label text, its shadow, and a shaded box. */
void build_floating_number_widget(s16 icon, s32 value_a, s32 value_b, s32 style, s16 compact, u16 unused_flags) {
    s32 tmp;
    s32 tmp2;
    s32 offset_x;
    s32 gap;
    s32 base_offset;
    s32 slot_x;
    s8 slot_y;
    s32 y_offset;
    s16 icon_held = icon;
    u8 *cursor;
    s32 style_hold = style;
    s32 count = 0;
    s16 style_byte;
    ObjectNodeHeader *obj;
    ObjectPosition *header;
    SpriteFrameState *meta;
    FloatingNumberWidget *sub;
    s32 *table_entry;
    u8 *base;
    u8 * base_2;
    void *new_buf;
    void *buf;
    void *prev_arg;
    register s32 hard_zero;
    u32 color1;
    u32 color2;
    u8 tail_flags;
    u32 tail_field1c;

    obj = (ObjectNodeHeader *)allocate_list_node(0x12, &scene_object_list_anchor.next);
    if (obj != NULL) {
        meta = obj->sprite;
        header = obj->position;
        sub = NODE_BODY(obj);
        if ((compact << 0x10) != 0) {
            meta->flags |= 1;
        }
        header->x.w.i = value_a;
        sub->field0A = value_a;
        header->y.w.i = value_b;
        sub->field0C = value_b;
        header->z.w.i = 0;
        sub->projection_mode = 1;
        meta->scale_x = 0x1000;
        meta->color.word = 0;
        obj->update_callback = update_fading_effect_scale;
        base = (u8 *)&sub->icon_tint_color;
        register_node(obj, transform_linked_quad_batches);
        style_byte = style_hold & 0xFF;
        cursor = base;
        sub->dismiss_predicate_id = (s16)((style_hold << 0x10) >> 0x18);
        sub->field00 = &sub->slots[0];
        sub->field04 = cursor;
        buf = allocate_text_record_buffer();
        sub->text_buffers[0] = buf;
        if (buf != NULL) {
            if (icon_held != 0) {
                count = 1;
                cursor = (u8 *)obj + 0x5C;
                slot_x = (s32)buf;
                /* BYTES: The first slot is stored through the node base. A pointer to the body used here changes the generated code. */
                ((FloatingNumberWidget *)NODE_BODY(obj))->slots[0] = (void *)slot_x;
                value_a = count;
                buf = hud_icon_record_lists[icon_held];
                buf = copy_record_list((void *)slot_x, buf);
                /* BYTES: The icon tint is stored through the node base. A pointer to the body used here changes the generated code. */
                ((FloatingNumberWidget *)NODE_BODY(obj))->icon_tint_color = 0x808080;
            } else {
                value_a = 0;
            }
            slot_x = (s32)buf;
            base_2 = (u8 *)hud_button_labels;
            table_entry = (s32 *)((style_byte * 4) + base_2);
            hard_zero = 0;
            sub->slots[count] = build_positioned_text_glyphs((void *)slot_x, *table_entry, hard_zero);
            style_hold = strlen(*table_entry) * 8;
            count++;
            tmp = value_a << 2;
            tmp += value_a;
            tmp2 = tmp << 1;
            offset_x = tmp2 + 0x80;
            if (((u16)compact << 0x10) != 0) {
                tmp = tmp2 + 0x76;
                tmp -= style_hold;
                offset_x = (s16)tmp;
            }
            offset_record_coordinates(buf, offset_x, (s16)((0 - ((DisplayCommand *)buf)->y) - 9));
            gap = 8;
            if (compact != 0) {
                gap = 4;
            }
            set_record_flags_and_negate_x(buf, gap);
            or_record_list_halfword_flags(buf, 0x20);
            or_flags_into_record_list(buf, 2);
            color1 = 0x808080;
            *(u32 *)cursor = color1;
            cursor += 4;
            buf = (u8 *)buf + 0x60;
            sub->slots[count++] = buf;
            slot_x = (s32)buf;
            prev_arg = (u8 *)buf - 0x60;
            new_buf = copy_record_list((void *)slot_x, prev_arg);
            slot_x = (s32)buf;
            buf = new_buf;
            offset_record_coordinates((void *)slot_x, 1, 1);
            color2 = 0x80808;
            tmp = count * sizeof(sub->slots[0]);
            count++;
            base_offset = -0xA;
            *(u32 *)cursor = color2;
            *(void **)((u8 *)sub->slots + tmp) = buf;
            ((ShadedQuadCommand *)buf)->command.code = 0x38;
            if (value_a == 0) {
                base_offset = -2;
            }
            y_offset = base_offset;
            if (compact != 0) {
                y_offset -= 2;
            }
            tmp = value_a << 1;
            tmp += value_a;
            tmp <<= 3;
            slot_x = style_hold + tmp;
            ((ShadedQuadCommand *)buf)->command.x = y_offset;
            ((ShadedQuadCommand *)buf)->command.y = -0xE;
            ((ShadedQuadCommand *)buf)->command.pad_08[1] = 0;
            ((ShadedQuadCommand *)buf)->command.pad_08[0] = 0;
            if (value_a == 0) {
                slot_x += 4;
            }
            slot_y = slot_x;
            if (compact != 0) {
                slot_x = 0x80000;
                slot_y -= 2;
                color2 = slot_x;
            } else {
                color2 = 0x80000;
            }
            ((ShadedQuadCommand *)buf)->command.width = slot_y;
            slot_y = 0x10;
            slot_x = 0xC0;
            ((ShadedQuadCommand *)buf)->command.height = slot_y;
            ((ShadedQuadCommand *)buf)->command.flags = slot_x;
            sub->box_color0 = 0;
            sub->box_color1 = 0;
            color2 |= 0x4008;
            sub->box_color2 = color2;
            sub->box_color3 = color2;
            ((ShadedQuadCommand *)buf)->command.color = sub->box_color0;
            ((ShadedQuadCommand *)buf)->colors.vertex1_color = sub->box_color1;
            ((ShadedQuadCommand *)buf)->colors.vertex2_color = sub->box_color2;
            tail_flags = ((ShadedQuadCommand *)buf)->command.code;
            tail_field1c = sub->box_color3;
            tail_flags |= 2;
            ((ShadedQuadCommand *)buf)->command.code = tail_flags;
            ((ShadedQuadCommand *)buf)->colors.vertex3_color = tail_field1c;
            buf = (u8 *)buf + sizeof(ShadedQuadCommand);
            sub->slots[count] = buf;
            ((DrawModeCommand *)buf)->opcode = 0x81;
            ((DrawModeCommand *)buf)->tpage = 0x20;
            ((DrawModeCommand *)buf)->dither = 0;
            ((DrawModeCommand *)buf)->flags = slot_x;
        }
        sub->fade_steps = 4;
        sub->fade_in_delay = unused_flags;
    }
}

/* Build the floating item widget for the owner item: allocate it and lay out its icon, name text, shadow and box. */
void build_owned_floating_number_widget(struct DungeonItemEntry *owner, s32 value_a, s32 value_b, s32 style, s16 compact, u16 flags) {
    u16 saved_flags;
    DungeonItemEntry *item = owner;
    s32 a_held = value_a;
    s32 b_held = value_b;
    s32 style_held = style;
    s16 compact_held = compact;
    u16 flags_held = flags;
    register s16 compact_s16;
    s32 offset;
    void *obj;
    ObjectNodeHeader *widget;
    s32 obj_2;
    s32 style_byte;
    s32 geom;
    s32 call_kind;
    ObjectNodeHeader **alloc_data;
    s32 copy_a;
    s32 copy_b;
    void *value_4;
    void *glyph_end;
    s32 tail;
    FloatingNumberWidget *sub;
    s32 *slots;
    u8 *text_buffer;
    u8 *records;
    ObjectPosition *header;
    void *part;
    SpriteFrameState *meta;

    call_kind = 0x12;
    saved_flags = flags_held;
    alloc_data = &scene_object_list_anchor.next;
    obj = allocate_list_node(call_kind, alloc_data);
    compact_s16 = compact_held;
    if (obj != 0) {
        widget = (ObjectNodeHeader *)obj;
        meta = widget->sprite;
        header = widget->position;
        sub = NODE_BODY(obj);
        header->x.w.i = a_held;
        header->y.w.i = b_held;
        sub->projection_mode = 1;
        meta->scale_x = 0x1000;
        meta->color.word = 0;
        widget->update_callback = update_fading_effect_scale;
        register_node(obj, transform_linked_quad_batches);
        call_kind = 3;
        style_byte = (s32) (style_held << 0x10) >> 0x18;
        sub->dismiss_predicate_id = (s16) style_byte;
        sub->field0A = a_held;
        sub->field0C = b_held;
        sub->field00 = sub->slots;
        sub->field04 = &sub->icon_tint_color;
        if (has_enough_available_nodes(call_kind) != 0) {
            text_buffer = allocate_text_record_buffer();
            slots = (obj + 0x5C);
            sub->text_buffers[0] = text_buffer;
            records = text_buffer;
            /* BYTES: The first slot is stored through the node base. A pointer to the body used here changes the generated code. */
            ((FloatingNumberWidget *)NODE_BODY(widget))->slots[0] = records;
            part = lookup_item_category_mapped_value(item->kind, item->subtype);
            style_held = 2;
            records = copy_record_list(records, part);
            or_record_list_halfword_flags(text_buffer, 0x20);
            or_flags_into_record_list(text_buffer, style_held);
            {
                s32 color_v0;
                color_v0 = 0x808080;
                /* BYTES: The icon tint is stored through the node base. A pointer to the body used here changes the generated code. */
                ((FloatingNumberWidget *)NODE_BODY(widget))->icon_tint_color = color_v0;
            }
            value_4 = get_unused_text_buffer();
            *append_item_name_with_value(item, value_4) = 0;
            glyph_end = decode_fullwidth_text(records, value_4, 0);
            {
                unsigned long mask_v1;
                mask_v1 = ~0x80000000UL;
                /* BYTES: The second slot is stored through the node base. A pointer to the body used here changes the generated code. */
                ((FloatingNumberWidget *)NODE_BODY(widget))->slots[1] = (void *)((unsigned long)glyph_end & mask_v1);
            }
            obj_2 = strlen(value_4) * 4;
            if ((compact_held << 0x10) != 0) {
                tail = 0x89 - obj_2;
                offset = (s16) tail;
            } else {
                offset = 0x8A;
            }
            offset_record_coordinates(records, offset, (s16) ((0 - ((DisplayCommand *)records)->y)
                - 0xE));
            offset = 8;
            if ((compact_s16 << 0x10) != 0) {
                offset = 4;
            }
            set_record_flags_and_negate_x(records, offset);
            or_record_list_halfword_flags(records, 0x20);
            or_flags_into_record_list(records, 2);
            {
                s32 color_v0;
                color_v0 = 0x808080;
                *slots = color_v0;
            }
            slots++;
            strlen(value_4);
            records = allocate_text_record_buffer();
            sub->text_buffers[1] = records;
            {
                unsigned long mask_v0;
                mask_v0 = ~0x80000000UL;
                sub->slots[style_held++] = (void *)((unsigned long)records & mask_v0);
            }
            copy_record_list(records, glyph_end);
            offset_record_coordinates(glyph_end, 1, 1);
            records = allocate_text_record_buffer();
            sub->text_buffers[2] = records;
            *slots = 0x80808;
            geom = 0x80000;
            sub->slots[style_held] = records;
            {
                ShadedQuadCommand *quad = (ShadedQuadCommand *)records;
                quad->command.code = 0x38U;
                quad->command.x = -0xA;
                quad->command.y = -0x10;
                quad->command.width = obj_2 + 0x18;
                quad->command.pad_08[1] = 0;
                quad->command.pad_08[0] = 0;
                quad->command.height = 0x14;
                quad->command.flags = 0xC0;
                sub->box_color0 = 0;
                sub->box_color1 = 0;
                geom |= 0x4008;
                sub->box_color2 = geom;
                sub->box_color3 = geom;
                quad->command.color = sub->box_color0;
                quad->colors.vertex1_color = sub->box_color1;
                copy_a = sub->box_color2;
                style_held++;
                quad->colors.vertex2_color = copy_a;
                copy_b = sub->box_color3;
                quad->command.code |= 2;
                quad->colors.vertex3_color = copy_b;
            }
            records += sizeof(ShadedQuadCommand);
            sub->slots[style_held] = records;
            {
                DrawModeCommand *draw_mode = (DrawModeCommand *)records;
                draw_mode->opcode = 0x81;
                draw_mode->tpage = 0x20;
                draw_mode->dither = 0;
                draw_mode->flags = 0xC0;
            }
        }
        sub->fade_steps = 4;
        flags_held = saved_flags;
        sub->fade_in_delay = flags_held;
    }
}

/* Advance the cyclic table index every four ticks and apply the selected entry. */
void cycle_dungeon_palette_row(EntityPanelObjectBody *state) {
    u16 ticks_left;
    u16 entry_index;

    ticks_left = state->ticks_remaining - 1;
    state->ticks_remaining = ticks_left;
    if ((ticks_left << 0x10) <= 0) {
        state->ticks_remaining = 4U;
        entry_index = state->palette_row_offset + 8;
        state->palette_row_offset = entry_index;
        if ((s16) entry_index >= 0x60) {
            state->palette_row_offset = 0U;
        }
        upload_vram_row_and_cache(((s16) state->palette_row_offset * 4) + dungeon_palette_row_sources, 0x7340, 1, 2);
    }
}


/* Install the palette-row callback on a new active node. */
void create_palette_cycle_object(void) {
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(0);
    if (object != 0) {
        object->update_callback = cycle_dungeon_palette_row;
    }
}

enum PanelMotionState {
    PANEL_MOTION_INIT = 0,
    PANEL_MOTION_ACCELERATE = 1,
    PANEL_MOTION_REVERSE = 2,
    PANEL_MOTION_WAIT = 3,
};

/* Advances timed motion phases, updates the output offset, and sets the global update flag. */
void advance_timed_panel_motion(TimedPanelMotionBody *animation, ObjectPosition *motion)
{
    s16 state;
    s16 countdown;
    ActorRecord *update_state;

    state = animation->phase;
    switch (state) {
    case PANEL_MOTION_INIT:
        animation->ticks_left = 0x10;
        animation->phase++;
    case PANEL_MOTION_ACCELERATE:
        motion->velocity_z.v -= 0x4000;
        countdown = animation->ticks_left - 1;
        animation->ticks_left = countdown;
        if (countdown < 0) {
            animation->ticks_left = 0x40;
            animation->phase++;
        }
        break;
    case PANEL_MOTION_REVERSE:
        motion->velocity_z.v += 0x6000;
        countdown = animation->ticks_left - 1;
        animation->ticks_left = countdown;
        if (countdown < 0) {
            animation->ticks_left = 0x3C;
            animation->phase++;
        }
    case PANEL_MOTION_WAIT:
        countdown = animation->ticks_left - 1;
        animation->ticks_left = countdown;
        if (countdown < 0) {
            motion->velocity_z.v = 0;
            animation->ticks_left = 0x3C;
            animation->phase++;
        }
        break;
    }
    update_state = primary_actor_record;
    motion->z.v -= motion->velocity_z.v;
    update_state->flags1C |= 0x40000000;
    *animation->tile_height = 0x20 - motion->z.w.i;
}
#include "shared/game_work.h"

#include "dungeon/level/generation_cell.h"

/* Creates an object at the given map position and updates its tile record. */
s32 create_map_position_object(s32 world_x, s32 world_z) {
    DungeonGenerationCell *tile;
    ObjectNodeHeader *object;
    s32 pos_x;
    s32 pos_z;
    void *init_object;
    void *init_data;

    TimedPanelMotionBody *state_fields;
    u16 inherited_value;
    ObjectPosition *transform;
    LitMeshSprite *render_state;

    pos_x = world_x;
    pos_z = world_z;
    tile = (DungeonGenerationCell *)g_game_work.map.cells;
    object = allocate_flagged_object_node(0x12);
    if (object != 0) {
        init_object = object;
        {
            void *slot = (void *)advance_timed_panel_motion;
            init_data = draw_linked_lit_meshes;
            object->update_callback = slot;
            register_node(init_object, init_data);
        }
        render_state = (LitMeshSprite *)object->sprite;
        render_state->scale[2] = 0x1000;
        render_state->scale[1] = 0x1000;
        render_state->scale[0] = 0x1000;
        render_state->mesh_index = 2;
        render_state->color.word = 0x808080;
        transform = object->position;
        transform->velocity_z.w.i = 6;
        transform->x.w.i = pos_x;
        transform->y.w.i = pos_z;
        tile += ((pos_x << 0xA) >> 0x10) + (((pos_z << 0xA) >> 0x10) << g_game_work.map.shiftX);
        state_fields = NODE_BODY(object);
        state_fields->tile_height = &tile->value;
        tile->kind = 3;
        transform->z.w.i = -*state_fields->tile_height;
        tile->value += 0x20;
        tile->flags |= 1;
        play_sound_if_enabled(0x603);
        inherited_value = primary_actor_record->facing;
        state_fields->heading = inherited_value;
    }
}

extern struct { s32 unk0; s32 pad[2]; } D_800814A0;

/* Advances the accumulator and decrements the counter, setting flags on underflow. */
void update_sprite_chain_countdown(SpriteChainEffectBody *counter, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 remaining;

    position->z.v += 0x8000;
    advance_sprite_animation_and_textures(sprite);
    remaining = counter->ticks_left - 1;
    counter->ticks_left = remaining;
    if (remaining < 0) {
        NODE_HEADER(counter)->flags |= NODE_REMOVE;
        D_800814A0.unk0 = D_800814A0.unk0 | OBJECT_REMOVE_PENDING;
    }
}
#include "shared/slus_callbacks.h"

typedef struct {
    s32 word[6];
} CopyBlock;

#include "dungeon/effect/sprite/shared_entries.h"

/* Creates an object from the source block and initializes its render part. */
void create_sprite_chain_effect(CopyBlock *source)
{
    ObjectNodeHeader *object;
    SpriteChainEffectBody *counter;
    SpriteFrameState *part;
    void *copy_data;
    CopyBlock *copy_dst;

    object = allocate_flagged_object_node(0x212);
    if (object != 0) {
        object->update_callback = update_sprite_chain_countdown;
        register_node(object, project_sprite_chain);
        copy_data = object->position;
        copy_dst = copy_data;
        *copy_dst = *source;

        part = object->sprite;
        part->color.word = 0x00808080;
        part->scale_y = 0x1000;
        part->scale_x = 0x1000;
        select_record_entry_and_value(part, shared_sprite_entries, 0);
        counter = NODE_BODY(object);
        counter->ticks_left = 0x20;
    }
}
