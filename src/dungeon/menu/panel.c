/* Dungeon status panels, HUD labels and their drawing commands. This file also animates the palette, floor exit platform and sprite effects. */
/* Dungeon status panels, HUD labels and their drawing commands. This file also animates the palette, floor exit platform and sprite effects. */
#include "dungeon/menu.h"
#include "dungeon/menu/panel_callbacks.h"
#include "dungeon/data.h"
#include "dungeon/player/held_item_kind_data.h"
#include "engine/audio/sequence.h"
#include "dungeon/item/message.h"
#include "shared/dungeon_item_entries.h"
#include "engine/menu.h"
#include "engine/scene.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/menu/panel.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_height_offsets.h"
#include "common.h"
#include "shared/object_node.h"
#include "sdk/libc.h"
#include "slus.h"
#include "slus/display_commands.h"
#include "shared/sprite_part_command.h"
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
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/game_work.h"
#include "dungeon/level/generation_cell.h"
#include "dungeon/level/map_cell_flags.h"
#include "shared/slus_callbacks.h"
#include "dungeon/effect/sprite/shared_entries.h"
#include "shared/item_ids.h"
#include "sdk/libgpu.h"

#define STATUS_ACTION_GLYPH_SLOTS 4
#define WIDGET_BUFFER_COUNT 4
#define WIDGET_LABEL_MASK 0xFF
#define HUD_ITEM_BUFFER_COUNT 3
#define WIDGET_LABEL_SLOT_WITH_ICON 1

/* Start of the text in each dungeon_menu_text_entries action label. */
#define ACTION_LABEL_TEXT_OFFSET 1 /* Skip the leading byte when drawing or measuring the action label */

/* Creates an entity panel with numeric labels, centered text, and a shaded background. */
ObjectNodeHeader *create_actor_status_panel(ActorRecord *actor) {
    char text[16];
    ObjectNodeHeader *node;
    ObjectPosition *position;
    ObjectPosition *actor_position;
    SpriteFrameState *sprite;
    ActorStatusPanel *panel;
    CommandSlot **command;
    SpriteColor *tint;
    CommandSlot *record;
    CommandSlot *quad;
    DrawModeCommand *draw_mode;
    s32 slot_index;
    s32 width;

    node = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (node != NULL) {
        sprite = node->sprite;
        position = node->position;
        sprite->scale_x = ONE;
        sprite->scale_y = ONE;
        sprite->color.word = COLOR_NEUTRAL;
        sprite->angle_y = -ANGLE_QUARTER_TURN;
        actor_position = NODE_HEADER(actor)->position;
        position->x.w.i = actor_position->x.w.i;
        position->y.w.i = actor_position->y.w.i;
        position->z.w.i = actor_position->z.w.i - (entity_height_offsets[actor->creature.species] + 80);
        node->update_callback = update_familiar_status_panel;
        register_node(node, transform_linked_quad_batches);
        panel = NODE_BODY(node);
        panel->actor = actor;
        command = panel->batch.commands = panel->commands;
        tint = panel->batch.tints = panel->tints;

        *command++ = actor_status_panel_frame_records;
        tint++->word = COLOR_NEUTRAL;

        record = alloc_text_record_buffer();
        panel->text_buffers[0] = record;
        if (record != NULL) {
            text[0] = text[2] = 9;
            text[1] = text[3] = 0x38;

            format_int_space_padded(actor->creature.hp, 3, &text[4]);
            *command++ = build_positioned_text_glyphs(&record->part, text, GLYPH_BASE_STYLE);
            offset_record_coordinates(&record->part, 8, (s16)-record->part.offset_y);
            set_record_flags_and_negate_x(&record->part, DISPLAY_FACING_TEST);
            record += 3;
            tint++->word = COLOR_NEUTRAL;

            format_int_space_padded(actor->creature.mp, 3, &text[4]);
            *command++ = build_positioned_text_glyphs(&record->part, text, GLYPH_BASE_STYLE);
            offset_record_coordinates(&record->part, 8, (s16)(-record->part.offset_y + 8));
            set_record_flags_and_negate_x(&record->part, DISPLAY_FACING_TEST);
            record += 3;
            tint++->word = COLOR_NEUTRAL;

            if (actor->creature.action_flags & ACTOR_ACTION_PENDING) {
                *command = decode_fullwidth_text(
                    &record->part,
                    dungeon_menu_text_entries[actor->creature.action_flags & ACTOR_ACTION_CODE_MASK] +
                        ACTION_LABEL_TEXT_OFFSET,
                    GLYPH_BASE_STYLE);
                slot_index = 4;
                width = strlen(
                    dungeon_menu_text_entries[actor->creature.action_flags & ACTOR_ACTION_CODE_MASK] +
                    ACTION_LABEL_TEXT_OFFSET);
            } else {
                *command = decode_fullwidth_text(&record->part, dungeon_menu_text_entries[4] + ACTION_LABEL_TEXT_OFFSET,
                                                 GLYPH_BASE_STYLE);
                slot_index = 4;
                width = strlen(dungeon_menu_text_entries[4] + ACTION_LABEL_TEXT_OFFSET);
            }
            width *= 4;
            offset_record_coordinates(&record->part, (s16)(((32 - width) >> 1) + 128),
                                      (s16)(-record->part.offset_y + 17));
            set_record_flags_and_negate_x(&record->part, DISPLAY_FACING_TEST);
            record += STATUS_ACTION_GLYPH_SLOTS;
            tint->word = COLOR_NEUTRAL;

            panel->commands[slot_index++] = record;

            quad = record;
            quad->color.code = GPU_POLY_G4;
            quad->color.x = -2;
            quad->color.y = -2;
            quad->color.pad_08[0] = quad->color.pad_08[1] = 0;
            quad->color.width = quad->color.height = 36;
            quad->color.flags = DISPLAY_LAST | 0x40; /* 0x40 counts only in an ellipse */
            panel->box_colors[0] = 0x202020;
            panel->box_colors[1] = 0x402020;
            panel->box_colors[2] = 0x204020;
            panel->box_colors[3] = 0x202040;
            quad->color.color = panel->box_colors[0];
            quad[1].colors.vertex1_color = panel->box_colors[1];
            quad[1].colors.vertex2_color = panel->box_colors[2];
            quad[1].colors.vertex3_color = panel->box_colors[3];
            quad->color.code |= GPU_CODE_SEMI_TRANS;
            record += DISPLAY_SHADED_SLOTS;
            draw_mode = &record->mode;
            panel->commands[slot_index] = record;
            draw_mode->opcode = DISPLAY_DRAW_MODE;
            draw_mode->tpage = BLEND_SUBTRACT;
            draw_mode->dither = GPU_DITHER_OFF;
            draw_mode->flags = DISPLAY_LAST | 0x40; /* 0x40 counts only in an ellipse */
        }
    }
    return node;
}

/* Allocates an object node without sprite or animation and returns its body as a text command buffer, or NULL. */
CommandSlot *alloc_text_record_buffer(void) {
    ObjectNodeHeader *node = alloc_flagged_object_node(0);
    CommandSlot *records = NULL;

    if (node != NULL) {
        records = NODE_BODY(node);
    }
    return records;
}

/* Moves every record of the list by the given offsets. */
void offset_record_coordinates(SpritePartTexture *record, s32 x_offset, s32 y_offset) {
    while (1) {
        record->offset_x += x_offset;
        record->offset_y += y_offset;
        if (record->flags < 0) {
            break;
        }
        record++;
    }
}

/* Sets the flags in every record of the list; flag 4 also negates the x offsets. */
void set_record_flags_and_negate_x(SpritePartTexture *record, s32 flags) {
    s32 record_flags = flags;

    flags &= DISPLAY_REVERSE_WINDING;
    for (;;) {
        record->flags |= record_flags;
        if (flags != 0) {
            record->offset_x = -record->offset_x;
        }
        if (record->flags < 0) {
            return;
        }
        record++;
    }
}

/*
 * Writes the palette (clut) of each sprite part record, including the last one, whose flags are
 * negative as a signed byte.
 */
void set_record_list_clut(SpritePartTexture *record, s16 clut) {
    while (1) {
        record->clut = clut;
        if (record->flags < 0) {
            break;
        }
        record++;
    }
}

/* Sets the flags in the texture page word of every record of the list. */
void or_record_list_halfword_flags(SpritePartTexture *record, s32 flag_mask) {
    for (;;) {
        record->tpage |= flag_mask;
        if (record->flags < 0) {
            return;
        }
        record++;
    }
}

/* Set flags in the second byte of each record through the end marker. */
void or_flags_into_record_list(SpritePartTexture *record, s32 flags) {
    for (;;) {
        record->code |= flags;
        if (record->flags < 0) {
            return;
        }
        record++;
    }
}

/* Copies the records through the end marker and returns the next free slot. */
CommandSlot *copy_record_list(CommandSlot *dest, const SpritePartTexture *src) {
    CommandSlot *output = dest;

    do {
        /* BYTES: The records are copied as words; a record assignment uses unaligned loads and stores. */
        const u32 *input = (const u32 *)src;
        output->words[0] = input[0];
        output->words[1] = input[1];
        output->words[2] = input[2];
        output++;
        if (src->flags < 0) {
            return output;
        }
        src++;
    } while (1);
}

/* Returns the last record of the list. */
SpritePartTexture *find_record_list_end(SpritePartTexture *record) {
    while (record->flags >= 0) {
        record++;
    }
    return record;
}

/* Returns whether the player record's selected_familiar is zero. */
s32 check_global_record_field_zero(void) {
    return dungeon_player_actor->selected_familiar == NULL;
}

/* Returns whether the player holds no item. */
s32 is_no_item_held(void) {
    return held_item_record.kind == ITEM_KIND_NONE;
}

/* Return 0 while the player's action is PLAYER_STATE_ITEM_TARGET, else 1. */
s32 check_current_record_value_not_29(void) {
    return dungeon_player_actor->actor.action_id != PLAYER_STATE_ITEM_TARGET;
}

enum HudFadeState {
    HUD_FADE_IN = 0,
    HUD_FADE_HOLD = 1,
    HUD_FADE_OUT = 2,
};

/* Opens and brightens a HUD label after its delay; when its dismissal test holds, closes and darkens it in four
 * steps and removes it with its text buffers. */
void update_floating_number_widget_fade(FloatingNumberWidget *widget, ObjectPosition *unused_position,
                                        SpriteFrameState *sprite_arg) {
    /* BYTES: As a plain pointer the sprite gets its register saved later in the entry code. */
    struct { SpriteFrameState *sprite; } view = {sprite_arg};
    CommandSlot *record;
    s32 i;
    u8 shade;

    if (hud_widget_fade_predicates[widget->dismiss_predicate_id]() != 0 && widget->fade_state < HUD_FADE_OUT) {
        widget->fade_steps = 4;
        widget->fade_state = HUD_FADE_OUT;
    }

    switch (widget->fade_state) {
    case HUD_FADE_HOLD:
        break;
    case HUD_FADE_IN:
        if ((s16)widget->fade_in_delay != 0) {
            widget->fade_in_delay--;
            break;
        }
        if (widget->fade_steps != 0) {
            view.sprite->scale_y += (ONE - view.sprite->scale_y) / widget->fade_steps;
            shade = view.sprite->color.c.b + (COLOR_NEUTRAL_LEVEL - view.sprite->color.c.b) / widget->fade_steps;
            view.sprite->color.c.r = view.sprite->color.c.g = view.sprite->color.c.b = shade;
            if (--widget->fade_steps == 0) {
                view.sprite->scale_y = ONE;
                view.sprite->color.word = COLOR_NEUTRAL;
                widget->fade_state++;
            }
        }
        break;
    case HUD_FADE_OUT:
        if (widget->fade_steps != 0) {
            view.sprite->scale_y += (0 - view.sprite->scale_y) / widget->fade_steps;
            shade = view.sprite->color.c.b + (0 - view.sprite->color.c.b) / widget->fade_steps;
            view.sprite->color.c.r = view.sprite->color.c.g = view.sprite->color.c.b = shade;
        }
        if (--widget->fade_steps <= 0) {
            for (i = 0;; i++) {
                record = widget->slots[i];
                if (COMMAND_SLOT_HAS_NOTICE(record)) {
                    noop_release_notification(&record->part);
                } else if (record == NULL) {
                    break;
                }
            }
            for (i = 0; i < WIDGET_BUFFER_COUNT; i++) {
                if (widget->text_buffers[i] != NULL) {
                    NODE_MARK_REMOVE(widget->text_buffers[i]);
                }
            }
            NODE_MARK_REMOVE(widget);
        }
        break;
    }
}

/* A FloatingNumberWidget tint slot colors the offset copy of the text. */
#define WIDGET_SHADOW_TINT 0x80808 /* Darkens the copy of the text that is its shadow */

/* Build the floating label widget with an optional icon, label text, its shadow, and a shaded box. */
void build_hud_button_label_widget(s16 icon, s32 x, s32 y, s32 label_and_dismissal_or_width, s16 mirrored,
                                   u16 fade_in_delay) {
    s16 label_x;
    s16 icon_width;
    s32 icons;
    s32 text_x;
    s32 offset_x;
    s32 base_left;
    s32 value;
    s8 box_extent;
    s32 left;
    SpriteColor *tint;
    SpriteColor *tints;
    s32 slot_index = 0;
    s16 label_index;
    ObjectNodeHeader *node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    FloatingNumberWidget *widget;
    char **label;
    char **labels;
    CommandSlot *record;
    CommandSlot *shadow_glyphs;
    u32 box_color;

    node = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (node != NULL) {
        sprite = node->sprite;
        position = node->position;
        widget = NODE_BODY(node);
        if (mirrored != HUD_LAYOUT_NORMAL) {
            sprite->flags |= SPRITE_FLIP_X;
        }
        position->x.w.i = x;
        widget->x = x;
        position->y.w.i = y;
        widget->y = y;
        position->z.w.i = 0;
        widget->projection_mode = 1;
        sprite->scale_x = ONE;
        sprite->color.word = 0;
        node->update_callback = update_floating_number_widget_fade;
        tints = widget->tints;
        register_node(node, transform_linked_quad_batches);
        label_index = label_and_dismissal_or_width & WIDGET_LABEL_MASK;
        tint = tints;
        widget->dismiss_predicate_id = ((s16)label_and_dismissal_or_width >> 8);
        widget->command_list = widget->slots;
        widget->tint_list = tint;
        record = alloc_text_record_buffer();
        widget->text_buffers[0] = record;
        if (record != NULL) {
            if (icon != HUD_BUTTON_NONE) {
                CommandSlot **slots = widget->slots;

                slot_index = WIDGET_LABEL_SLOT_WITH_ICON;
                tint = &tints[WIDGET_LABEL_SLOT_WITH_ICON];
                /* BYTES: The start of the icon records and the box width share this integer; a record pointer here moves the box width to another register. */
                value = (s32)record;
                slots[0] = (CommandSlot *)value;
                icons = slot_index;
                record = hud_icon_record_lists[icon];
                record = copy_record_list(slots[0], &record->part);
                tints[0].word = COLOR_NEUTRAL;
            } else {
                icons = 0;
            }
            labels = hud_button_labels;
            label = labels + label_index;
            widget->slots[slot_index] = build_positioned_text_glyphs(&record->part, *label, GLYPH_BASE_STYLE);
            label_and_dismissal_or_width = strlen(*label) * 8;
            slot_index++;
            text_x = icons * 10;
            offset_x = text_x + 128;
            if ((u16)mirrored << 16) {
                label_x = text_x + 118;
                label_x -= label_and_dismissal_or_width;
                offset_x = label_x;
            }
            offset_record_coordinates(&record->part, offset_x, (s16)(-record->part.offset_y - 9));
            set_record_flags_and_negate_x(&record->part, mirrored != HUD_LAYOUT_NORMAL ? DISPLAY_REVERSE_WINDING
                                                                                       : DISPLAY_FACING_TEST);
            or_record_list_halfword_flags(&record->part, BLEND_ADD);
            or_flags_into_record_list(&record->part, GPU_CODE_SEMI_TRANS);
            tint->word = COLOR_NEUTRAL;
            tint++;
            record += 8;
            widget->slots[slot_index++] = record;
            shadow_glyphs = record;
            record = copy_record_list(record, &shadow_glyphs[-8].part);
            offset_record_coordinates(&shadow_glyphs->part, 1, 1);
            tint->word = WIDGET_SHADOW_TINT;
            widget->slots[slot_index++] = record;
            base_left = -10;
            record->color.code = GPU_POLY_G4;
            if (icons == 0) {
                base_left = -2;
            }
            left = base_left;
            if (mirrored != HUD_LAYOUT_NORMAL) {
                left -= 2;
            }
            icon_width = icons * 24;
            value = label_and_dismissal_or_width + icon_width;
            record->color.x = left;
            record->color.y = -14;
            record->color.pad_08[0] = record->color.pad_08[1] = 0;
            if (icons == 0) {
                value += 4;
            }
            box_extent = value;
            if (mirrored != HUD_LAYOUT_NORMAL) {
                value = 0x80000;
                box_extent -= 2;
                box_color = value;
            } else {
                box_color = 0x80000;
            }
            record->color.width = box_extent;
            box_extent = 0x10;
            value = DISPLAY_LAST | 0x40; /* 0x40 counts only in an ellipse */
            record->color.height = box_extent;
            record->color.flags = value;
            widget->box_colors[0] = 0;
            widget->box_colors[1] = 0;
            box_color |= 0x4008;
            widget->box_colors[2] = box_color;
            widget->box_colors[3] = box_color;
            record->color.color = widget->box_colors[0];
            record[1].colors.vertex1_color = widget->box_colors[1];
            record[1].colors.vertex2_color = widget->box_colors[2];
            record[1].colors.vertex3_color = widget->box_colors[3];
            record->color.code |= GPU_CODE_SEMI_TRANS;
            record += DISPLAY_SHADED_SLOTS;
            widget->slots[slot_index] = record;
            record->mode.opcode = DISPLAY_DRAW_MODE;
            record->mode.tpage = BLEND_ADD;
            record->mode.dither = GPU_DITHER_OFF;
            record->mode.flags = value;
        }
        widget->fade_steps = 4;
        widget->fade_in_delay = fade_in_delay;
    }
}

/* Corners 2 and 3 form the lower edge of the item backdrop. */
#define WIDGET_BOX_LOWER_RGB 0x84008 /* Give both lower corners of the item backdrop the same green tint */

/* Build the floating item widget for the owner item: allocate it and lay out its icon, name text, shadow and box. */
void build_item_icon_and_name_widget(struct DungeonItemEntry *item, s32 x, s32 y, s32 dismiss_style, s16 mirrored,
                                     u16 fade_in_delay) {
    ObjectNodeHeader *node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    FloatingNumberWidget *widget;
    CommandSlot *record;
    CommandSlot *name_glyphs;
    char *name;
    SpriteColor *tints;
    SpriteColor *tint;
    s32 slot_index = 0;
    s32 width;
    s32 offset;

    node = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (node != NULL) {
        sprite = node->sprite;
        position = node->position;
        widget = NODE_BODY(node);
        position->x.w.i = x;
        position->y.w.i = y;
        widget->projection_mode = 1;
        sprite->scale_x = ONE;
        sprite->color.word = 0;
        node->update_callback = update_floating_number_widget_fade;
        tints = widget->tints;
        register_node(node, transform_linked_quad_batches);
        widget->dismiss_predicate_id = (s16)dismiss_style >> 8;
        widget->x = x;
        widget->y = y;
        widget->command_list = widget->slots;
        widget->tint_list = tints;
        if (has_enough_available_nodes(HUD_ITEM_BUFFER_COUNT) != 0) {
            CommandSlot *icon;
            const SpritePartTexture *icon_records;

            icon = alloc_text_record_buffer();
            tint = &tints[WIDGET_LABEL_SLOT_WITH_ICON];
            widget->text_buffers[0] = icon;
            record = icon;
            widget->slots[slot_index++] = record;
            icon_records = get_item_icon(item->kind, item->subtype);
            record = copy_record_list(record, icon_records);
            or_record_list_halfword_flags(&icon->part, BLEND_ADD);
            or_flags_into_record_list(&icon->part, GPU_CODE_SEMI_TRANS);
            tints[0].word = COLOR_NEUTRAL;
            name = get_unused_text_buffer();
            *append_item_name_with_value(item, name) = 0;
            name_glyphs = decode_fullwidth_text(&record->part, name, GLYPH_BASE_STYLE);
            widget->slots[slot_index++] = COMMAND_SLOT_WITH_NOTICE(name_glyphs);
            width = strlen(name) * 4;
            if (mirrored != HUD_LAYOUT_NORMAL) {
                offset = (s16)(137 - width);
            } else {
                offset = 138;
            }
            offset_record_coordinates(&record->part, offset, (s16)(-record->part.offset_y - 14));
            set_record_flags_and_negate_x(&record->part, mirrored != HUD_LAYOUT_NORMAL ? DISPLAY_REVERSE_WINDING
                                                                                       : DISPLAY_FACING_TEST);
            or_record_list_halfword_flags(&record->part, BLEND_ADD);
            or_flags_into_record_list(&record->part, GPU_CODE_SEMI_TRANS);
            tint->word = COLOR_NEUTRAL;
            tint++;
            strlen(name);
            record = alloc_text_record_buffer();
            widget->text_buffers[1] = record;
            widget->slots[slot_index++] = COMMAND_SLOT_WITH_NOTICE(record);
            copy_record_list(record, &name_glyphs->part);
            offset_record_coordinates(&name_glyphs->part, 1, 1);

            record = alloc_text_record_buffer();
            widget->text_buffers[2] = record;
            tint->word = WIDGET_SHADOW_TINT;
            widget->slots[slot_index++] = record;
            record->color.code = GPU_POLY_G4;
            record->color.x = -10;
            record->color.y = -16;
            record->color.width = width + 24;
            record->color.pad_08[0] = record->color.pad_08[1] = 0;
            record->color.height = 20;
            record->color.flags = DISPLAY_LAST | 0x40; /* 0x40 counts only in an ellipse */
            widget->box_colors[0] = 0;
            widget->box_colors[1] = 0;
            widget->box_colors[2] = WIDGET_BOX_LOWER_RGB;
            widget->box_colors[3] = WIDGET_BOX_LOWER_RGB;
            record->color.color = widget->box_colors[0];
            record[1].colors.vertex1_color = widget->box_colors[1];
            record[1].colors.vertex2_color = widget->box_colors[2];
            record[1].colors.vertex3_color = widget->box_colors[3];
            record->color.code |= GPU_CODE_SEMI_TRANS;
            record += DISPLAY_SHADED_SLOTS;
            widget->slots[slot_index] = record;
            record->mode.opcode = DISPLAY_DRAW_MODE;
            record->mode.tpage = BLEND_ADD;
            record->mode.dither = GPU_DITHER_OFF;
            record->mode.flags = DISPLAY_LAST | 0x40; /* 0x40 counts only in an ellipse */
        }
        widget->fade_steps = 4;
        widget->fade_in_delay = fade_in_delay;
    }
}

/* Advance the cyclic table index every four ticks and apply the selected entry. */
void cycle_dungeon_palette_row(EntityPanelObjectBody *body) {
    body->ticks_remaining--;
    if (body->ticks_remaining <= 0) {
        body->ticks_remaining = 4;
        body->palette_row_offset += 8;
        if (body->palette_row_offset >= 96) {
            body->palette_row_offset = 0;
        }
        upload_vram_row_and_cache((body->palette_row_offset * 2) + dungeon_palette_row_sources, CLUT_ID(0, 461), 1,
                                  PALETTES_NOT_KEPT);
    }
}

/* Install the palette-row callback on a new active node. */
void create_palette_cycle_object(void) {
    ObjectNodeHeader *object;

    object = alloc_flagged_object_node(0);
    if (object != NULL) {
        object->update_callback = cycle_dungeon_palette_row;
    }
}

enum PanelMotionState {
    PANEL_MOTION_INIT = 0,
    PANEL_MOTION_SLOW_DOWN = 1,
    PANEL_MOTION_SPEED_UP = 2,
    PANEL_MOTION_COAST = 3,
};

/* Moves the floor exit platform through its phases, sets the cell height from it and has the player refresh
 * its ground height. */
void animate_floor_exit_platform(TimedPanelMotionBody *animation, ObjectPosition *motion) {
    ActorRecord *primary_actor;

    switch (animation->phase) {
    case PANEL_MOTION_INIT:
        animation->ticks_left = 16;
        animation->phase++;
    /* fallthrough */
    case PANEL_MOTION_SLOW_DOWN:
        motion->velocity_z.v -= WORLD_UNITS(1) / 4;
        animation->ticks_left--;
        if (animation->ticks_left < 0) {
            animation->ticks_left = 64;
            animation->phase++;
        }
        break;
    case PANEL_MOTION_SPEED_UP:
        motion->velocity_z.v += 0x6000;
        animation->ticks_left--;
        if (animation->ticks_left < 0) {
            animation->ticks_left = 60;
            animation->phase++;
        }
    /* fallthrough */
    case PANEL_MOTION_COAST:
        animation->ticks_left--;
        if (animation->ticks_left < 0) {
            motion->velocity_z.v = 0;
            animation->ticks_left = 60;
            animation->phase++;
        }
        break;
    }
    primary_actor = primary_actor_record;
    motion->z.v -= motion->velocity_z.v;
    primary_actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
    *animation->tile_height = FLOOR_STEP_HEIGHT - motion->z.w.i;
}

/* Mesh selected by create_floor_exit_platform for the moving floor tile. */
#define FLOOR_EXIT_PLATFORM_MESH 2 /* Draw the moving platform under the player at the floor exit */

/* Creates the platform under the player's tile at the floor exit; the tile becomes a block whose height follows it. */
void create_floor_exit_platform(s32 world_x, s32 world_y) {
    DungeonGenerationCell *cell = g_game_work.map.cells;
    ObjectNodeHeader *node;
    TimedPanelMotionBody *body;
    ObjectPosition *position;
    LitMeshSprite *mesh;

    node = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (node != NULL) {
        node->update_callback = animate_floor_exit_platform;
        register_node(node, draw_linked_lit_meshes);
        mesh = (LitMeshSprite *)node->sprite;
        mesh->scale[0] = mesh->scale[1] = mesh->scale[2] = ONE;
        mesh->mesh_index = FLOOR_EXIT_PLATFORM_MESH;
        mesh->color.word = COLOR_NEUTRAL;
        position = node->position;
        position->velocity_z.w.i = 6;
        position->x.w.i = world_x;
        position->y.w.i = world_y;
        cell += ((world_x << 10) >> 16) + (((world_y << 10) >> 16) << g_game_work.map.shiftX);
        body = NODE_BODY(node);
        body->tile_height = &cell->height;
        cell->kind = CELL_KIND_BLOCK;
        position->z.w.i = -*body->tile_height;
        cell->height += FLOOR_STEP_HEIGHT;
        cell->flags |= TILE_SHOWS_NEIGHBOR_SIDES;
        play_sound_if_enabled(AUDIO_LIFT_OR_STAR);
        body->heading = primary_actor_record->creature.facing;
    }
}

/* Each frame moves the sprite half a unit down and animates it, then marks the node for removal once its countdown
 * runs out. */
void update_sprite_chain_countdown(SpriteChainEffectBody *counter, ObjectPosition *position, SpriteFrameState *sprite) {
    position->z.v += WORLD_UNITS(1) / 2;
    advance_sprite_animation_and_textures(sprite);
    counter->ticks_left--;
    if (counter->ticks_left < 0) {
        NODE_HEADER(counter)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates a sprite effect that starts with the position and velocity of the origin and lasts for a countdown of 32. */
void create_sprite_chain_effect(ObjectPosition *origin) {
    ObjectNodeHeader *object;
    SpriteChainEffectBody *counter;
    SpriteFrameState *part;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = update_sprite_chain_countdown;
        register_node(object, project_sprite_chain);
        *object->position = *origin;

        part = object->sprite;
        part->color.word = COLOR_NEUTRAL;
        part->scale_x = part->scale_y = ONE;
        select_record_entry_and_value(part, shared_sprite_entries, 0);
        counter = NODE_BODY(object);
        counter->ticks_left = 32;
    }
}
