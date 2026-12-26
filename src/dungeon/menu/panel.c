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

/* Creates an entity panel with numeric labels, centered text, and a shaded background. */
void *create_actor_status_panel(ActorRecord *actor)
{
    char text[16];
    ActorStatusPanelNode *node;
    ObjectPosition *position;
    ObjectPosition *actor_position;
    SpriteFrameState *sprite;
    ActorStatusPanel *panel;
    TextCommandSlot *record;
    TextCommandSlot *quad;
    DrawModeCommand *draw_mode;
    s32 count;
    SpriteColor *tint;
    s32 width;

    /* BYTES: The fields are addressed from the node, not from the body; through a body pointer the addresses move. */
    node = (ActorStatusPanelNode *)allocate_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (node != NULL) {
        sprite = node->header.sprite;
        position = node->header.position;
        sprite->scale_x = ONE;
        sprite->scale_y = ONE;
        sprite->color.word = COLOR_NEUTRAL;
        sprite->angle_y = 0xFC00;
        actor_position = NODE_HEADER(actor)->position;
        position->x.w.i = actor_position->x.w.i;
        position->y.w.i = actor_position->y.w.i;
        position->z.w.i = actor_position->z.w.i - (entity_height_offsets[actor->species] + 0x50);
        node->header.update_callback = update_attached_effect_position;
        register_node(&node->header, transform_linked_quad_batches);
        panel = &node->body;
        panel->actor = actor;
        panel->command_list = panel->commands;
        panel->tint_list = panel->tints;
        node->body.commands[0] = actor_status_panel_frame_records;
        node->body.tints[0].word = COLOR_NEUTRAL;
        record = allocate_text_record_buffer();
        panel->text_buffers[0] = record;
        if (record != NULL) {
            text[0] = text[2] = 9;
            text[1] = text[3] = 0x38;
            format_int_space_padded(actor->hp, 3, &text[4]);
            node->body.commands[1] = build_positioned_text_glyphs(&record->part, text, 0);
            offset_record_coordinates(&record->part, 8, (s16)-record->part.offset_y);
            set_record_flags_and_negate_x(&record->part, 8);
            record += 3;
            node->body.tints[1].word = COLOR_NEUTRAL;
            format_int_space_padded(actor->mp, 3, &text[4]);
            node->body.commands[2] = build_positioned_text_glyphs(&record->part, text, 0);
            offset_record_coordinates(&record->part, 8, (s16)(-record->part.offset_y + 8));
            set_record_flags_and_negate_x(&record->part, 8);
            record += 3;
            node->body.tints[2].word = COLOR_NEUTRAL;
            tint = &panel->tints[3];
            if (actor->action_flags & ACTOR_ACTION_PENDING) {
                node->body.commands[3] = decode_fullwidth_text(&record->part, dungeon_menu_text_entries[actor->action_flags & ACTOR_ACTION_CODE_MASK] + 1, 0);
                count = 4;
                width = strlen(dungeon_menu_text_entries[actor->action_flags & ACTOR_ACTION_CODE_MASK] + 1);
            } else {
                node->body.commands[3] = decode_fullwidth_text(&record->part, dungeon_menu_text_entries[4] + 1, 0);
                count = 4;
                width = strlen(dungeon_menu_text_entries[4] + 1);
            }
            width *= 4;
            offset_record_coordinates(&record->part, (s16)(((0x20 - width) >> 1) + 0x80), (s16)(-record->part.offset_y + 0x11));
            set_record_flags_and_negate_x(&record->part, 8);
            record += 4;
            tint->word = COLOR_NEUTRAL;
            panel->commands[count++] = record;

            quad = record;
            quad->box.code = GPU_POLY_G4;
            quad->box.x = -2;
            quad->box.y = -2;
            quad->box.pad_08[0] = quad->box.pad_08[1] = 0;
            quad->box.width = quad->box.height = 0x24;
            quad->box.flags = 0xC0;
            panel->box_colors[0] = 0x202020;
            panel->box_colors[1] = 0x402020;
            panel->box_colors[2] = 0x204020;
            panel->box_colors[3] = 0x202040;
            quad->box.color = panel->box_colors[0];
            quad[1].corner_colors.vertex1_color = panel->box_colors[1];
            quad[1].corner_colors.vertex2_color = panel->box_colors[2];
            quad[1].corner_colors.vertex3_color = panel->box_colors[3];
            quad->box.code |= GPU_CODE_SEMI_TRANS;
            record += 2;
            draw_mode = &record->draw_mode;
            panel->commands[count] = draw_mode;
            draw_mode->opcode = DISPLAY_DRAW_MODE;
            draw_mode->tpage = 0x40;
            draw_mode->dither = 0;
            draw_mode->flags = 0xC0;
        }
    }
    return node;
}

/*
 * Allocates an unflagged object node and returns its data address at offset 0x20, or zero if
 * allocation fails.
 */
TextCommandSlot *allocate_text_record_buffer(void) {
    ObjectNodeHeader *node = allocate_flagged_object_node(0);
    TextCommandSlot *records = NULL;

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

    flags &= 4;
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
void set_record_list_value(SpritePartTexture *record, s16 clut) {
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
void *copy_record_list(void *dest, const SpritePartTexture *src) {
    s32 *output = dest;

    do {
        /* BYTES: The records are copied as words; a record assignment uses unaligned loads and stores. */
        const s32 *input = (const s32 *)src;
        output[0] = input[0];
        output[1] = input[1];
        output[2] = input[2];
        output += 3;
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
    return ((PlayerRecord *)dungeon_actor_ring_anchor)->selected_familiar == 0;
}

/* Returns whether held_item_kind_alias is zero. */
s32 is_no_item_held(void) {
    return held_item_kind_alias == 0;
}

/* Return whether the player record's action_id differs from 0x29. */
s32 check_current_record_value_not_29(void) {
    return dungeon_actor_ring_anchor->action_id != PLAYER_STATE_ITEM_TARGET;
}

enum HudFadeState {
    HUD_FADE_IN = 0,
    HUD_FADE_HOLD = 1,
    HUD_FADE_OUT = 2,
};


/* Updates effect scale and brightness, then releases its objects when fading out ends. */
void update_fading_effect_scale(FloatingNumberWidget *widget, ObjectPosition *unused_position, SpriteFrameState *sprite_arg)
{
    /* BYTES: As a plain pointer the sprite gets its register saved later in the entry code. */
    struct { SpriteFrameState *sprite; } view = {sprite_arg};
    void *record;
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
                if ((s32)record > 0) {
                    noop_release_notification(record);
                } else if (record == NULL) {
                    break;
                }
            }
            for (i = 0; i < 4; i++) {
                if (widget->text_buffers[i] != NULL) {
                    NODE_MARK_REMOVE(widget->text_buffers[i]);
                }
            }
            NODE_MARK_REMOVE(widget);
        }
        break;
    }
}

/* Build the floating label widget with an optional icon, label text, its shadow, and a shaded box. */
void build_floating_number_widget(s16 icon, s32 x, s32 y, s32 style, s16 compact, u16 delay) {
    s16 width;
    s32 icons;
    s32 text_x;
    s32 offset_x;
    s32 base_left;
    s32 value;
    s8 box_width;
    s32 left;
    u32 *tint;
    u32 *tints;
    s32 count = 0;
    s16 label_index;
    FloatingNumberWidgetNode *node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    FloatingNumberWidget *widget;
    char **label;
    char **labels;
    TextCommandSlot *record;
    TextCommandSlot *text;
    u32 box_color;

    /* BYTES: The fields are addressed from the node, not from the body; through a body pointer the addresses move. */
    node = (FloatingNumberWidgetNode *)allocate_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (node != NULL) {
        sprite = node->header.sprite;
        position = node->header.position;
        widget = &node->body;
        if (compact != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        }
        position->x.w.i = x;
        widget->field0A = x;
        position->y.w.i = y;
        widget->field0C = y;
        position->z.w.i = 0;
        widget->projection_mode = 1;
        sprite->scale_x = ONE;
        sprite->color.word = 0;
        node->header.update_callback = update_fading_effect_scale;
        tints = widget->tints;
        register_node(&node->header, transform_linked_quad_batches);
        label_index = style & 0xFF;
        tint = tints;
        widget->dismiss_predicate_id = ((s16)style >> 8);
        widget->command_list = widget->slots;
        widget->tint_list = tint;
        record = allocate_text_record_buffer();
        widget->text_buffers[0] = record;
        if (record != NULL) {
            if (icon != 0) {
                count = 1;
                tint = &node->body.tints[1];
                /* BYTES: The start of the icon records and the box width share this integer; a record pointer here moves the box width to another register. */
                value = (s32)record;
                node->body.slots[0] = (void *)value;
                icons = count;
                record = hud_icon_record_lists[icon];
                record = copy_record_list(node->body.slots[0], &record->part);
                node->body.tints[0] = COLOR_NEUTRAL;
            } else {
                icons = 0;
            }
            labels = hud_button_labels;
            label = labels + label_index;
            widget->slots[count] = build_positioned_text_glyphs(&record->part, *label, 0);
            style = strlen(*label) * 8;
            count++;
            text_x = icons * 10;
            offset_x = text_x + 0x80;
            if ((u16)compact << 0x10) {
                width = text_x + 0x76;
                width -= style;
                offset_x = width;
            }
            offset_record_coordinates(&record->part, offset_x, (s16)(-record->part.offset_y - 9));
            set_record_flags_and_negate_x(&record->part, compact != 0 ? 4 : 8);
            or_record_list_halfword_flags(&record->part, 0x20);
            or_flags_into_record_list(&record->part, 2);
            *tint = COLOR_NEUTRAL;
            tint++;
            record += 8;
            widget->slots[count++] = record;
            text = record;
            record = copy_record_list(record, &text[-8].part);
            offset_record_coordinates(&text->part, 1, 1);
            *tint = 0x80808;
            widget->slots[count++] = record;
            base_left = -0xA;
            record->box.code = GPU_POLY_G4;
            if (icons == 0) {
                base_left = -2;
            }
            left = base_left;
            if (compact != 0) {
                left -= 2;
            }
            width = icons * 24;
            value = style + width;
            record->box.x = left;
            record->part.offset_y = -0xE;
            record->box.pad_08[0] = record->box.pad_08[1] = 0;
            if (icons == 0) {
                value += 4;
            }
            box_width = value;
            if (compact != 0) {
                value = 0x80000;
                box_width -= 2;
                box_color = value;
            } else {
                box_color = 0x80000;
            }
            record->box.width = box_width;
            box_width = 0x10;
            value = 0xC0;
            record->box.height = box_width;
            record->box.flags = value;
            widget->box_color0 = 0;
            widget->box_color1 = 0;
            box_color |= 0x4008;
            widget->box_color2 = box_color;
            widget->box_color3 = box_color;
            record->box.color = widget->box_color0;
            record[1].corner_colors.vertex1_color = widget->box_color1;
            record[1].corner_colors.vertex2_color = widget->box_color2;
            record[1].corner_colors.vertex3_color = widget->box_color3;
            record->box.code |= GPU_CODE_SEMI_TRANS;
            record += 2;
            widget->slots[count] = record;
            record->draw_mode.opcode = DISPLAY_DRAW_MODE;
            record->draw_mode.tpage = 0x20;
            record->draw_mode.dither = 0;
            record->draw_mode.flags = value;
        }
        widget->fade_steps = 4;
        widget->fade_in_delay = delay;
    }
}

/* Build the floating item widget for the owner item: allocate it and lay out its icon, name text, shadow and box. */
void build_owned_floating_number_widget(struct DungeonItemEntry *item, s32 x, s32 y, s32 style, s16 compact, u16 delay) {
    FloatingNumberWidgetNode *node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    FloatingNumberWidget *widget;
    TextCommandSlot *record;
    SpritePartTexture *shadow;
    char *name;
    u32 *tint;
    s32 count;
    s32 width;
    s32 offset;

    /* BYTES: The fields are addressed from the node, not from the body; through a body pointer the addresses move. */
    node = (FloatingNumberWidgetNode *)allocate_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (node != NULL) {
        sprite = node->header.sprite;
        position = node->header.position;
        widget = &node->body;
        position->x.w.i = x;
        position->y.w.i = y;
        widget->projection_mode = 1;
        sprite->scale_x = ONE;
        sprite->color.word = 0;
        node->header.update_callback = update_fading_effect_scale;
        register_node(&node->header, transform_linked_quad_batches);
        widget->dismiss_predicate_id = (s16)style >> 8;
        widget->field0A = x;
        widget->field0C = y;
        widget->command_list = widget->slots;
        widget->tint_list = widget->tints;
        if (has_enough_available_nodes(3) != 0) {
            TextCommandSlot *icon;
            void *source;

            icon = allocate_text_record_buffer();
            tint = &widget->tints[1];
            widget->text_buffers[0] = icon;
            record = icon;
            node->body.slots[0] = record;
            source = lookup_item_category_mapped_value(item->kind, item->subtype);
            count = 2;
            record = copy_record_list(record, source);
            or_record_list_halfword_flags(&icon->part, 0x20);
            or_flags_into_record_list(&icon->part, 2);
            node->body.tints[0] = COLOR_NEUTRAL;
            name = get_unused_text_buffer();
            *append_item_name_with_value(item, name) = 0;
            shadow = decode_fullwidth_text(&record->part, name, 0);
            node->body.slots[1] = (void *)((unsigned long)shadow & ~0x80000000UL);
            width = strlen(name) * 4;
            if ((compact << 0x10) != 0) {
                offset = (s16)(0x89 - width);
            } else {
                offset = 0x8A;
            }
            offset_record_coordinates(&record->part, offset, (s16)(-record->part.offset_y - 0xE));
            set_record_flags_and_negate_x(&record->part, compact != 0 ? 4 : 8);
            or_record_list_halfword_flags(&record->part, 0x20);
            or_flags_into_record_list(&record->part, 2);
            *tint = COLOR_NEUTRAL;
            tint++;
            strlen(name);
            record = allocate_text_record_buffer();
            widget->text_buffers[1] = record;
            widget->slots[count++] = (void *)((unsigned long)record & ~0x80000000UL);
            copy_record_list(record, shadow);
            offset_record_coordinates(shadow, 1, 1);

            record = allocate_text_record_buffer();
            widget->text_buffers[2] = record;
            *tint = 0x80808;
            widget->slots[count++] = record;
            record->box.code = GPU_POLY_G4;
            record->box.x = -0xA;
            record->part.offset_y = -0x10;
            record->box.width = width + 0x18;
            record->box.pad_08[0] = record->box.pad_08[1] = 0;
            record->box.height = 0x14;
            record->box.flags = 0xC0;
            widget->box_color0 = 0;
            widget->box_color1 = 0;
            widget->box_color2 = 0x84008;
            widget->box_color3 = 0x84008;
            record->box.color = widget->box_color0;
            record[1].corner_colors.vertex1_color = widget->box_color1;
            record[1].corner_colors.vertex2_color = widget->box_color2;
            record[1].corner_colors.vertex3_color = widget->box_color3;
            record->box.code |= GPU_CODE_SEMI_TRANS;
            record += 2;
            widget->slots[count] = record;
            record->draw_mode.opcode = DISPLAY_DRAW_MODE;
            record->draw_mode.tpage = 0x20;
            record->draw_mode.dither = 0;
            record->draw_mode.flags = 0xC0;
        }
        widget->fade_steps = 4;
        widget->fade_in_delay = delay;
    }
}

/* Advance the cyclic table index every four ticks and apply the selected entry. */
void cycle_dungeon_palette_row(EntityPanelObjectBody *body) {
    body->ticks_remaining--;
    if (body->ticks_remaining <= 0) {
        body->ticks_remaining = 4;
        body->palette_row_offset += 8;
        if (body->palette_row_offset >= 0x60) {
            body->palette_row_offset = 0;
        }
        upload_vram_row_and_cache((body->palette_row_offset * 2) + dungeon_palette_row_sources, CLUT_ID(0, 461), 1, PALETTES_NOT_KEPT);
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
    ActorRecord *update_state;

    switch (animation->phase) {
    case PANEL_MOTION_INIT:
        animation->ticks_left = 0x10;
        animation->phase++;
    /* fallthrough */
    case PANEL_MOTION_ACCELERATE:
        motion->velocity_z.v -= WORLD_UNITS(1) / 4;
        animation->ticks_left--;
        if (animation->ticks_left < 0) {
            animation->ticks_left = 0x40;
            animation->phase++;
        }
        break;
    case PANEL_MOTION_REVERSE:
        motion->velocity_z.v += 0x6000;
        animation->ticks_left--;
        if (animation->ticks_left < 0) {
            animation->ticks_left = 0x3C;
            animation->phase++;
        }
    /* fallthrough */
    case PANEL_MOTION_WAIT:
        animation->ticks_left--;
        if (animation->ticks_left < 0) {
            motion->velocity_z.v = 0;
            animation->ticks_left = 0x3C;
            animation->phase++;
        }
        break;
    }
    update_state = primary_actor_record;
    motion->z.v -= motion->velocity_z.v;
    update_state->flags1C |= ACTOR_REFRESH_GROUND;
    *animation->tile_height = 0x20 - motion->z.w.i;
}

/* Creates an object at the given map position and updates its tile record. */
void create_map_position_object(s32 world_x, s32 world_y) {
    DungeonGenerationCell *cell = g_game_work.map.cells;
    ObjectNodeHeader *node;
    TimedPanelMotionBody *body;
    ObjectPosition *position;
    LitMeshSprite *mesh;

    node = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (node != NULL) {
        node->update_callback = advance_timed_panel_motion;
        register_node(node, draw_linked_lit_meshes);
        mesh = (LitMeshSprite *)node->sprite;
        mesh->scale[0] = mesh->scale[1] = mesh->scale[2] = ONE;
        mesh->mesh_index = 2;
        mesh->color.word = COLOR_NEUTRAL;
        position = node->position;
        position->velocity_z.w.i = 6;
        position->x.w.i = world_x;
        position->y.w.i = world_y;
        cell += ((world_x << 0xA) >> 0x10) + (((world_y << 0xA) >> 0x10) << g_game_work.map.shiftX);
        body = NODE_BODY(node);
        body->tile_height = &cell->value;
        cell->kind = CELL_KIND_BLOCK;
        position->z.w.i = -*body->tile_height;
        cell->value += FLOOR_STEP_HEIGHT;
        cell->flags |= TILE_SHOWS_NEIGHBOR_SIDES;
        play_sound_if_enabled(0x603);
        body->heading = primary_actor_record->facing;
    }
}


/* Advances the accumulator and decrements the counter, setting flags on underflow. */
void update_sprite_chain_countdown(SpriteChainEffectBody *counter, ObjectPosition *position, SpriteFrameState *sprite) {
    position->z.v += WORLD_UNITS(1) / 2;
    advance_sprite_animation_and_textures(sprite);
    counter->ticks_left--;
    if (counter->ticks_left < 0) {
        NODE_HEADER(counter)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates an object from the source block and initializes its render part. */
void create_sprite_chain_effect(ObjectPosition *origin)
{
    ObjectNodeHeader *object;
    SpriteChainEffectBody *counter;
    SpriteFrameState *part;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != 0) {
        object->update_callback = update_sprite_chain_countdown;
        register_node(object, project_sprite_chain);
        *object->position = *origin;

        part = object->sprite;
        part->color.word = COLOR_NEUTRAL;
        part->scale_x = part->scale_y = ONE;
        select_record_entry_and_value(part, shared_sprite_entries, 0);
        counter = NODE_BODY(object);
        counter->ticks_left = 0x20;
    }
}
